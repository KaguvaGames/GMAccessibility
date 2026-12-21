// What macOS and iOS share
#pragma once
#import <Foundation/Foundation.h>

#include "../core/ac_core.h"

namespace ac::apple
{
    inline NSString* string(const std::string& t)
    {
        NSString* s = [[NSString alloc] initWithBytes:t.data() length:t.size() encoding:NSUTF8StringEncoding];
        if (s) return s;
        std::u16string u = to_utf16(t); // broken text
        return [NSString stringWithCharacters:reinterpret_cast<const unichar*>(u.data()) length:u.size()];
    }
    inline std::string text(NSString* s)
    {
        const char* t = s.UTF8String;
        return t ? t : "";
    }

    void on_main(void (^block)());
    void speech_end();
}
