//
// Created by Laughing Muffin on 18.09.2023
//
//======================================================================================================================
#pragma once
//======================================================================================================================
#include <Globals.h>
#include <Menu.h>
#include <imgui_internal.h>   // GImGui->Windows: retangulo de todas as janelas para o toque
#include <cfloat>
#include <mutex>
#include <vector>

//======================================================================================================================
// TOQUE SEM HOOK (Java -> ImGui)
// O hook do template original (InputConsumer::initializeMotionEvent na libinput.so) NAO existe no Android 16
// (a classe virou InputConsumerNoResampling) e depende do ShadowHook, que nao inicia em emulador x86.
// Por isso o Java (TouchBridge) entrega os MotionEvent da janela do jogo via MuffinSurface.Touch(). Quando o hook
// de libinput esta ativo (g_InputHookStub != null) o Java NAO envia, para nao duplicar eventos.
// Fila com mutex: Touch() roda no thread principal; o ImGui so pode ser tocado no thread do GL (native_Tick).
//======================================================================================================================
struct TouchEvt { int action; float x, y; };   // action: 0=DOWN 1=UP 2=MOVE 3=CANCEL (igual ao MotionEvent)
static std::mutex g_TouchMutex;
static std::vector<TouchEvt> g_TouchQueue;
static float g_MenuRect[4] = {0, 0, 0, 0};     // x, y, w, h da janela do menu (px), atualizado a cada frame
static std::vector<ImVec4> g_WinRects;         // x, y, w, h de TODAS as janelas ImGui visiveis (menu, BuffPanel...)
static bool g_MenuAnyPopup = false;            // combo/popup aberto: o menu ocupa alem do retangulo
static constexpr size_t kMaxQueuedTouches = 256;

static void native_Touch(JNIEnv *, jclass, jint action, jfloat x, jfloat y) {
    if (!g_Initialized) return;
    std::lock_guard<std::mutex> lk(g_TouchMutex);
    if (g_TouchQueue.size() >= kMaxQueuedTouches) g_TouchQueue.erase(g_TouchQueue.begin());
    g_TouchQueue.push_back({action, x, y});
}

static jboolean native_IsOverMenu(JNIEnv *, jclass, jfloat x, jfloat y) {
    if (!g_Initialized) return JNI_FALSE;
    std::lock_guard<std::mutex> lk(g_TouchMutex);
    if (g_MenuAnyPopup) return JNI_TRUE;
    const float m = 6.0f;  // folga de alguns pixels em volta da barra
    if (x >= g_MenuRect[0] - m && x <= g_MenuRect[0] + g_MenuRect[2] + m &&
        y >= g_MenuRect[1] - m && y <= g_MenuRect[1] + g_MenuRect[3] + m) return JNI_TRUE;
    // janelas extras dos mods (ex.: "Buffs ativos"): sem isto o toque nelas ia para o jogo e o ImGui nunca via
    for (const ImVec4 &r: g_WinRects)
        if (x >= r.x - m && x <= r.x + r.z + m && y >= r.y - m && y <= r.y + r.w + m) return JNI_TRUE;
    return JNI_FALSE;
}

static jboolean native_InputHooked(JNIEnv *, jclass) { return g_InputHookStub != nullptr ? JNI_TRUE : JNI_FALSE; }

// chamado no thread do GL, antes de ImGui::NewFrame()
static void DrainTouchQueue() {
    std::vector<TouchEvt> evts;
    {
        std::lock_guard<std::mutex> lk(g_TouchMutex);
        evts.swap(g_TouchQueue);
    }
    if (evts.empty()) return;
    ImGuiIO &io = ImGui::GetIO();
    for (const TouchEvt &e : evts) {
        io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
        io.AddMousePosEvent(e.x, e.y);
        if (e.action == 0) {
            io.AddMouseButtonEvent(0, true);
        } else if (e.action == 1 || e.action == 3) {
            io.AddMouseButtonEvent(0, false);
            io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);   // dedo saiu: nada fica "hovered"
        }
    }
}

//======================================================================================================================
static jobject getGlobalContext() {
    jclass activityThread = global_env->FindClass(OBFUSCATE("android/app/ActivityThread"));
    jmethodID currentActivityThread = global_env->GetStaticMethodID(activityThread, OBFUSCATE(
            "currentActivityThread"), OBFUSCATE("()Landroid/app/ActivityThread;"));
    jobject at = global_env->CallStaticObjectMethod(activityThread, currentActivityThread);

    jmethodID getApplication = global_env->GetMethodID(activityThread, OBFUSCATE("getApplication"),
                                                       OBFUSCATE("()Landroid/app/Application;"));
    jobject context = global_env->CallObjectMethod(at, getApplication);
    return context;
}

//======================================================================================================================
void setupConfigFile() {

    jobject context = getGlobalContext();
    if (!context) {
        Error_Log("I'm stupid and failed to get context apparently!");
        exit(999);
    }

    // get context object class once
    auto contextClass = global_env->FindClass(OBFUSCATE("android/content/Context"));

    // get files dir absolute path
    auto filesDirPtr = global_env->GetMethodID(contextClass, OBFUSCATE("getFilesDir"),
                                               OBFUSCATE("()Ljava/io/File;"));
    auto filesDirObject = global_env->CallObjectMethod(context, filesDirPtr);
    auto filesDirClass = global_env->GetObjectClass(filesDirObject);

    auto getFilesDirAbsolutePathMethod = global_env->GetMethodID(filesDirClass,
                                                                 OBFUSCATE("getAbsolutePath"),
                                                                 OBFUSCATE("()Ljava/lang/String;"));

    const char *filesDir = global_env->GetStringUTFChars(
            (jstring) global_env->CallObjectMethod(filesDirObject, getFilesDirAbsolutePathMethod),
            0);

    strcat(Vars.StylePath, filesDir);
    strcat(Vars.StylePath, OBFUSCATE("/"));
    char *name_cstr = new char[StyleVars.name.length() + 1];
    strcpy(name_cstr, StyleVars.name.c_str());
    strcat(Vars.StylePath, name_cstr);
}

//======================================================================================================================
void native_Init(JNIEnv *env, jclass clazz, jobject surface) {

    if (g_Initialized)
        return;

    g_NativeWindow = ANativeWindow_fromSurface(env, surface);

    ImGui::CreateContext();
    ImGuiStyle *style = &ImGui::GetStyle();
    style->WindowTitleAlign = ImVec2(0, 0.50);
    style->FrameBorderSize = 1;
    style->WindowRounding = 5.3f;
    style->ScrollbarRounding = 0;
    style->FramePadding = ImVec2(8, 6);
    style->ScaleAllSizes(2.0f);
    style->ScrollbarSize /= 1;
    style->WindowMinSize = ImVec2(400, 180);

    ImGuiIO *io = &ImGui::GetIO();

    ImGui_ImplAndroid_Init(g_NativeWindow);
    ImGui_ImplOpenGL3_Init(OBFUSCATE("#version 100"));

    ImFontConfig font_cfg;
    ImFontConfig ttf_cfg;
    ttf_cfg.FontDataOwnedByAtlas = false;   // myFont e um array estatico: o atlas nao pode dar free nele
    io->Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t *>(myFont), sizeof(myFont), 28, &ttf_cfg);

    font_cfg.SizePixels = 28;
    io->Fonts->AddFontDefault(&font_cfg);

    // fonte grande dos titulos do menu (main.h); mesma TTF, rasterizada em 56 px para nao borrar
    MainMenu::titleFont = io->Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t *>(myFont), sizeof(myFont), 56,
                                                           &ttf_cfg);

    // load config once
    StyleVars = LoadStyles();

    g_Initialized = true;

}

//======================================================================================================================
void native_SurfaceChanged(JNIEnv *env, jclass clazz, jobject gl, jint width, jint height) {

    // get some info to setup menu
    glWidth = width;
    glHeight = height;
    Debug_Log("W - %d | H - %d", width, height);
    glViewport(0, 0, width, height);

    // update imgui display size
    ImGuiIO *io = &ImGui::GetIO();
    io->DisplaySize = ImVec2((float) width, (float) height);

}

//======================================================================================================================
void native_Tick(JNIEnv *env, jclass clazz, jobject thiz) {

    DrainTouchQueue();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame(glWidth, glHeight);
    ImGui::NewFrame();

    // tema do ImGui escolhido no menu: vale para as janelas dos mods (Buffs ativos, Troca do inimigo...)
    switch (StyleVars.style_selection) {
        case 0: ImGui::StyleColorsClassic(); break;
        case 1: ImGui::StyleColorsLight(); break;
        case 2: ImGui::StyleColorsDark(); break;
        case 3: ImGui::StyleColorsGreenBlue(); break;
        case 4: ImGui::StyleColorsRedDark(); break;
        case 5: ImGui::StyleColorsDeepDark(); break;
        case 6: ImGui::StyleColorsGoldenDark(); break;
        case 7: ImGui::StyleColorsDarkGray(); break;
        case 8: ImGui::StyleColorsGray(); break;
        case 9: ImGui::StyleColorsSoftDarkRed(); break;
        case 10: ImGui::StyleColorsSteamHalfLife(); break;
    }

    // menu principal (main.h: cabecalho, abas, cards, paginas)
    MainMenu::Draw((float) glWidth, (float) glHeight);

    // guarda onde o menu esta, para o Java decidir se um toque e do menu (e nao deixar vazar pro jogo)
    {
        const bool popup = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
        std::lock_guard<std::mutex> lk(g_TouchMutex);
        g_MenuRect[0] = MainMenu::lastPos.x; g_MenuRect[1] = MainMenu::lastPos.y;
        g_MenuRect[2] = MainMenu::lastSize.x; g_MenuRect[3] = MainMenu::lastSize.y;
        g_MenuAnyPopup = popup;
    }

    // callbacks onFrame dos mods (ESP etc.), ainda dentro do frame ImGui
    ModFrame();

    ImGui::Render();

    // depois do Render todas as janelas deste frame ja fecharam: Active = desenhada agora. A janela interna
    // "Debug##Default" fica Active=false quando ninguem a usa, entao nao entra.
    {
        std::vector<ImVec4> rects;
        ImGuiContext &g = *ImGui::GetCurrentContext();
        for (ImGuiWindow *w: g.Windows) {
            if (!w || !w->Active || w->Hidden || (w->Flags & ImGuiWindowFlags_ChildWindow)) continue;
            rects.emplace_back(w->Pos.x, w->Pos.y, w->Size.x, w->Size.y);
        }
        std::lock_guard<std::mutex> lk(g_TouchMutex);
        g_WinRects.swap(rects);
    }

    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

//======================================================================================================================
void native_Shutdown(JNIEnv *env, jclass clazz) {

    if (!g_Initialized)
        return;

    // shut down everything
    g_Initialized = false;
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplAndroid_Shutdown();
    ImGui::DestroyContext();
    ANativeWindow_release(g_NativeWindow);

}

//======================================================================================================================
jboolean native_Initialized(JNIEnv *env, jclass clazz) { return g_Initialized; }

//======================================================================================================================
jstring native_stringFromJNI(JNIEnv *env, jclass clazz) {
    std::string jniString = "🥴";
    return env->NewStringUTF(jniString.c_str());
}

//======================================================================================================================
int registerNativeFunctions(JNIEnv *env) {

    // declare the array of native methods you want to register
    // JAVA NAME | JAVA SIGNATURE | POINTER TO NATIVE IMPLEMENTATION
    JNINativeMethod methods[] = {
            {OBFUSCATE("Init"),           OBFUSCATE(
                                                  "(Landroid/view/Surface;)V"),                       reinterpret_cast<void *>(native_Init)},
            {OBFUSCATE("SurfaceChanged"), OBFUSCATE(
                                                  "(Ljavax/microedition/khronos/opengles/GL10;II)V"), reinterpret_cast<void *>(native_SurfaceChanged)},
            {OBFUSCATE("Tick"),           OBFUSCATE(
                                                  "(Lorg/muffin/imgui/muffin/MuffinSurface;)V"),      reinterpret_cast<void *>(native_Tick)},
            {OBFUSCATE("Shutdown"),       OBFUSCATE(
                                                  "()V"),                                             reinterpret_cast<void *>(native_Shutdown)},
            {OBFUSCATE("Initialized"),    OBFUSCATE(
                                                  "()Z"),                                             reinterpret_cast<void *>(native_Initialized)},
            {OBFUSCATE("Touch"),          OBFUSCATE("(IFF)V"),                                        reinterpret_cast<void *>(native_Touch)},
            {OBFUSCATE("IsOverMenu"),     OBFUSCATE("(FF)Z"),                                         reinterpret_cast<void *>(native_IsOverMenu)},
            {OBFUSCATE("InputHooked"),    OBFUSCATE("()Z"),                                           reinterpret_cast<void *>(native_InputHooked)}
    };

    // let's find class and ensure it's there
    jclass clazz = env->FindClass(OBFUSCATE("org/muffin/imgui/muffin/MuffinSurface"));
    if (!clazz)
        return -1;

    // pass everything to register method under JNIEnv
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return -1;

    // declare a new array of native methods you want to register, you can do it more than once :)
    JNINativeMethod moreMethods[] = {
            {OBFUSCATE("stringFromJNI"), OBFUSCATE("()Ljava/lang/String;"),
             reinterpret_cast<void *>(native_stringFromJNI)}
    };

    // MainActivity only exists in this demo app. When libimgui.so is injected into another app the
    // class is missing: clear the ClassNotFoundException and carry on instead of failing JNI_OnLoad.
    jclass anotherClazz = env->FindClass(OBFUSCATE("org/muffin/imgui/MainActivity"));
    if (!anotherClazz) {
        if (env->ExceptionCheck())
            env->ExceptionClear();
        return 0;
    }

    // register them :=)
    if (env->RegisterNatives(anotherClazz, moreMethods,
                             sizeof(moreMethods) / sizeof(moreMethods[0])) != 0)
        return -1;

    return 0;
}
//======================================================================================================================