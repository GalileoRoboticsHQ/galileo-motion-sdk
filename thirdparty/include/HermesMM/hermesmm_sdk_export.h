#ifndef HERMESMM_SDK_EXPORT_H_
#define HERMESMM_SDK_EXPORT_H_

#if defined(_MSC_VER) || defined(__MINGW32__)
    #ifdef HERMESMM_SDK_EXPORTS
        #define HERMESMM_API __declspec(dllexport)
    #else
        #define HERMESMM_API __declspec(dllimport)
    #endif
#elif defined(__GNUC__) || defined(__clang__)
#define HERMESMM_API __attribute__((visibility("default")))
#endif

#endif // HERMESMM_SDK_EXPORT_H_
