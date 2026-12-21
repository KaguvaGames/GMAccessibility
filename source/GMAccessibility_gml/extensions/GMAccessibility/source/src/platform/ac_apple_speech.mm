// macOS and iOS: speech with AVSpeechSynthesizer. Everything happens on the main queue
#import <AVFoundation/AVFoundation.h>

#include "ac_apple.h"

@interface GMAccessibilitySpeaker : NSObject <AVSpeechSynthesizerDelegate>
@property(nonatomic, strong) AVSpeechSynthesizer* synthesizer;
@property(nonatomic, strong) AVSpeechUtterance* now;
@property(nonatomic) int number;
@property(nonatomic) BOOL began;
@property(nonatomic) BOOL held; // paused, maybe before the text began
@property(nonatomic) int tries;
@property(nonatomic) NSRange word;
@end

@implementation GMAccessibilitySpeaker

- (instancetype)init
{
    self = [super init];
    _synthesizer = [AVSpeechSynthesizer new];
    _synthesizer.delegate = self;
    return self;
}

- (void)speak:(const ac::Utterance&)u
{
    AVSpeechUtterance* s = [AVSpeechUtterance speechUtteranceWithString:ac::apple::string(u.text)];
    if (!u.voice.empty())
    {
        AVSpeechSynthesisVoice* v = [AVSpeechSynthesisVoice voiceWithIdentifier:ac::apple::string(u.voice)];
        if (v) s.voice = v;
    }
    // Apple's scale is 0 to 1 with 0.5 as normal. Half of it below normal; above, 1 is about four times
    float normal = AVSpeechUtteranceDefaultSpeechRate;
    float rate = u.rate <= 1 ? normal * float(u.rate) : normal + (AVSpeechUtteranceMaximumSpeechRate - normal) * float((u.rate - 1) / 3);
    s.rate = MAX(AVSpeechUtteranceMinimumSpeechRate, MIN(AVSpeechUtteranceMaximumSpeechRate, rate));
    s.pitchMultiplier = float(u.pitch);
    s.volume = float(u.volume);
    self.number = u.id;
    self.tries = 0;
    self.word = NSMakeRange(NSNotFound, 0);
    [self begin:s];
}

- (void)begin:(AVSpeechUtterance*)s
{
    self.now = s;
    self.began = NO;
    [self.synthesizer speakUtterance:s];
    // right after another text was stopped the system can lose this one, without a word. Without a voice or a sound device it never begins
    __weak GMAccessibilitySpeaker* me = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{ [me lost:s]; });
}

- (void)lost:(AVSpeechUtterance*)s
{
    if (self.now != s || self.began || self.held) return;
    if (++self.tries < 4)
    {
        AVSpeechUtterance* again = [AVSpeechUtterance speechUtteranceWithString:s.speechString];
        again.voice = s.voice;
        again.rate = s.rate;
        again.pitchMultiplier = s.pitchMultiplier;
        again.volume = s.volume;
        self.now = nil;
        [self.synthesizer stopSpeakingAtBoundary:AVSpeechBoundaryImmediate];
        [self begin:again];
        return;
    }
    int number = self.number;
    [self silence];
    ac::speech_event(number, ac::SpeechFailed);
}

- (void)forget
{
    self.now = nil;
    self.number = 0;
    self.held = NO;
}

- (void)hold:(BOOL)on
{
    if (!self.now) return;
    self.held = on;
    if (on) [self.synthesizer pauseSpeakingAtBoundary:AVSpeechBoundaryImmediate];
    else [self.synthesizer continueSpeaking];
}

- (void)silence
{
    [self forget];
    if (self.synthesizer.paused) [self.synthesizer continueSpeaking];
    [self.synthesizer stopSpeakingAtBoundary:AVSpeechBoundaryImmediate];
}

- (void)speechSynthesizer:(AVSpeechSynthesizer*)synthesizer didStartSpeechUtterance:(AVSpeechUtterance*)utterance
{
    AVSpeechUtterance* s = utterance;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (s != self.now) return;
        self.began = YES;
        if (self.held) [self.synthesizer pauseSpeakingAtBoundary:AVSpeechBoundaryImmediate];
        ac::speech_event(self.number, ac::Started);
    });
}

- (void)speechSynthesizer:(AVSpeechSynthesizer*)synthesizer willSpeakRangeOfSpeechString:(NSRange)range utterance:(AVSpeechUtterance*)utterance
{
    AVSpeechUtterance* s = utterance;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (s != self.now || range.location == NSNotFound) return;
        // some voices give both halves of an emoji
        if (range.location < s.speechString.length && CFStringIsSurrogateLowCharacter([s.speechString characterAtIndex:range.location])) return;
        if (NSEqualRanges(range, self.word)) return;
        self.word = range;
        std::string t = ac::apple::text(s.speechString);
        std::size_t a = ac::utf16_to_byte(t, range.location), b = ac::utf16_to_byte(t, range.location + range.length);
        ac::speech_event(self.number, ac::Word, int(a), int(b - a));
    });
}

- (void)over:(AVSpeechUtterance*)utterance event:(int)event
{
    AVSpeechUtterance* s = utterance;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (s != self.now) return;
        if (!self.began && event == ac::Stopped) // the stop of the text before hit this one
        {
            [self lost:s];
            return;
        }
        int number = self.number;
        [self forget];
        ac::speech_event(number, event);
    });
}
- (void)speechSynthesizer:(AVSpeechSynthesizer*)synthesizer didFinishSpeechUtterance:(AVSpeechUtterance*)utterance { [self over:utterance event:ac::Finished]; }
// Only somebody else stops it: our own stop forgets the text first
- (void)speechSynthesizer:(AVSpeechSynthesizer*)synthesizer didCancelSpeechUtterance:(AVSpeechUtterance*)utterance { [self over:utterance event:ac::Stopped]; }
@end

namespace ac::apple
{
    static GMAccessibilitySpeaker* the_speaker;

    static GMAccessibilitySpeaker* speaker()
    {
        if (!the_speaker) the_speaker = [GMAccessibilitySpeaker new];
        return the_speaker;
    }

    void on_main(void (^block)())
    {
        if (NSThread.isMainThread) block();
        else dispatch_async(dispatch_get_main_queue(), block);
    }

    void speech_end()
    {
        // the synthesizer stays: a new one that comes right after another's end never speaks
        on_main(^{ [the_speaker silence]; });
    }
}

namespace ac::platform
{
    void voices(VoicesCallback callback)
    {
        // the first time this takes a while (Apple reads the list from a service)
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            std::vector<Voice> found;
            AVSpeechSynthesisVoice* standard = [AVSpeechSynthesisVoice voiceWithLanguage:nil];
            for (AVSpeechSynthesisVoice* v in [AVSpeechSynthesisVoice speechVoices])
            {
                Voice out;
                out.id = apple::text(v.identifier);
                out.name = apple::text(v.name);
                out.language = apple::text(v.language);
                out.is_default = standard && [v.identifier isEqualToString:standard.identifier];
                found.push_back(out);
            }
            callback(!found.empty(), found);
        });
    }

    // Always later, also on the main thread: an event must not come before accessibility_tts_speak returns
    bool speak(const Utterance& u)
    {
        Utterance copy = u;
        dispatch_async(dispatch_get_main_queue(), ^{ [apple::speaker() speak:copy]; });
        return true;
    }
    void speak_stop() { dispatch_async(dispatch_get_main_queue(), ^{ [apple::the_speaker silence]; }); }
    int speak_pause() { dispatch_async(dispatch_get_main_queue(), ^{ [apple::the_speaker hold:YES]; }); return Ok; }
    int speak_resume() { dispatch_async(dispatch_get_main_queue(), ^{ [apple::the_speaker hold:NO]; }); return Ok; }
}
