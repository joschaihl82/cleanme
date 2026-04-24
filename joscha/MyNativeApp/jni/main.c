#include <android/log.h>
#include <android_native_app_glue.h>

#define LOGI(...) ((void)__android_log_print(ANDROID_LOG_INFO, "MyNativeApp", __VA_ARGS__))

/* Beispiel: sehr kleine Event‑Loop, zeichnet nichts, loggt Lifecycle */
void handle_cmd(struct android_app* app, int32_t cmd) {
    switch (cmd) {
    case APP_CMD_INIT_WINDOW:
        LOGI("Window init");
        break;
    case APP_CMD_TERM_WINDOW:
        LOGI("Window term");
        break;
    case APP_CMD_START:
        LOGI("Start");
        break;
    case APP_CMD_STOP:
        LOGI("Stop");
        break;
    case APP_CMD_DESTROY:
        LOGI("Destroy");
        break;
    }
}

void android_main(struct android_app* state) {
    app_dummy(); /* Verhindert Linker-Optimierung weg */
    state->onAppCmd = handle_cmd;
    LOGI("android_main started");

    /* Einfacher Loop: auf Events warten, beenden bei Destroy */
    while (1) {
        int events;
        struct android_poll_source* source;
        if (ALooper_pollAll(0, NULL, &events, (void**)&source) >= 0) {
            if (source) source->process(state, source);
            if (state->destroyRequested) {
                LOGI("destroyRequested -> exit");
                return;
            }
        }
        /* Hier könnte Rendering/Logik laufen */
    }
}
