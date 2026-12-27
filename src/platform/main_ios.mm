// iOS: вікно, власний цикл кадрів (60 або 120), вібрація, пам'ять.
#include "platform.h"
#include "sdl_common.h"
#include <SDL3/SDL_main.h>
#import <QuartzCore/QuartzCore.h>
#import <UIKit/UIKit.h>
#include <mach/mach.h>

static SDL_Renderer* gRenderer = nullptr;
static Game gGame;
static bool gActive = true, gBusy = false;
static int gFps = 60;
static bool gDemo = false; static double gT0 = 0; static int gTold = 0;

@interface GameLoop : NSObject
@property(nonatomic, strong) CADisplayLink* link;
@end
@implementation GameLoop
- (void)start {
    self.link = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];
    [self applyRate];
    [self.link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}
- (void)applyRate {
    // Для 120 на iPhone потрібен ще ключ CADisableMinimumFrameDurationOnPhone в Info.plist
    if (@available(iOS 15.0, *)) {
        float f = gFps;
        self.link.preferredFrameRateRange = gFps > 60 ? CAFrameRateRangeMake(80, f, f) : CAFrameRateRangeMake(60, 60, 60);
    } else self.link.preferredFramesPerSecond = gFps;
}
- (void)tick:(CADisplayLink*)l {
    if (gBusy) return;   // події SDL крутять той самий цикл, тож другий захід пропускаємо
    gBusy = true;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_WILL_ENTER_BACKGROUND) gActive = false;
        if (e.type == SDL_EVENT_DID_ENTER_FOREGROUND) gActive = true;
        handleEvent(gGame, e);
    }
    if (gDemo) {
        if (gT0 == 0) gT0 = l.timestamp;
        double t = l.timestamp - gT0; int k = int(t / 1.5) % 4; static const Vec2 D[4] = {{1, 0}, {0, 0}, {-1, 0}, {0, 0}};
        gGame.keys(D[k], false, false, false);
        if (int(t) / 5 > gTold) { gTold = int(t) / 5; SDL_Log("демо: кадр %.2f мс, пам'ять %.0f МБ, спрайтів %d", gGame.lastWorkMs(), plat::memoryMB(), gGame.sprites()); }
    }
    if (gActive) { gGame.frame(l.timestamp); SDL_RenderPresent(gRenderer); }
    gBusy = false;
}
@end
static GameLoop* gLoop;

// Згортання приходить поза звичайною чергою: зберегтися треба негайно
static bool SDLCALL watch(void*, SDL_Event* e) {
    if (e->type == SDL_EVENT_WILL_ENTER_BACKGROUND || e->type == SDL_EVENT_TERMINATING) { gGame.background(true); gLoop.link.paused = YES; gActive = false; }
    if (e->type == SDL_EVENT_DID_ENTER_FOREGROUND) { gActive = true; gGame.background(false); gLoop.link.paused = NO; }
    return true;
}
namespace plat {
float pointScale() { float d = SDL_GetWindowPixelDensity(gWindow); return d > 0 ? d : 3; }
Insets safeArea() {
    SDL_Rect r; int w, h;
    if (!SDL_GetWindowSafeArea(gWindow, &r) || !SDL_GetWindowSize(gWindow, &w, &h)) return {};
    return {float(r.x), float(r.y), float(w - r.x - r.w), float(h - r.y - r.h)};
}
bool tablet() { return UIDevice.currentDevice.userInterfaceIdiom == UIUserInterfaceIdiomPad; }
int maxHz() { static int hz = int(UIScreen.mainScreen.maximumFramesPerSecond); return hz; }
void setFps(int f) { gFps = std::min(f, maxHz()); [gLoop applyRate]; }
float memoryMB() {
    task_vm_info_data_t i; mach_msg_type_number_t n = TASK_VM_INFO_COUNT;
    return task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&i), &n) == KERN_SUCCESS ? float(i.phys_footprint / 1048576.0) : 0;
}
void haptic(Haptic h) {
    static UIImpactFeedbackGenerator* g[3];
    int k = int(h);
    if (!g[k]) g[k] = [[UIImpactFeedbackGenerator alloc] initWithStyle:k == 0 ? UIImpactFeedbackStyleLight : k == 1 ? UIImpactFeedbackStyleMedium : UIImpactFeedbackStyleHeavy];
    [g[k] impactOccurred];
}
}  // namespace plat

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) if (!SDL_strcmp(argv[i], "--demo")) gDemo = true;
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2");   // перший помах по індикатору лише показує його
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    if (!SDL_Init(SDL_INIT_VIDEO)) { SDL_Log("SDL: %s", SDL_GetError()); return 1; }
    gWindow = SDL_CreateWindow("GAME01", 0, 0, SDL_WINDOW_FULLSCREEN | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_BORDERLESS);
    gRenderer = gWindow ? SDL_CreateRenderer(gWindow, "metal") : nullptr;
    if (!gRenderer) gRenderer = SDL_CreateRenderer(gWindow, nullptr);
    if (!gRenderer) { SDL_Log("рендер: %s", SDL_GetError()); return 1; }
    gLoop = [GameLoop new];
    if (!gGame.init(gRenderer)) { SDL_Log("гра не запустилась: бракує ресурсів"); return 1; }
    if (gDemo) { gGame.settings().stats = true; gGame.play(); }
    int pw = 0, ph = 0; SDL_GetWindowSizeInPixels(gWindow, &pw, &ph); plat::Insets in = plat::safeArea();
    SDL_Log("екран %dx%d, рендер %s, безпечна зона %.0f %.0f %.0f %.0f, до %d Гц", pw, ph, SDL_GetRendererName(gRenderer), in.l, in.t, in.r, in.b, plat::maxHz());
    SDL_AddEventWatch(watch, nullptr);
    [gLoop start];
    return 0;   // далі програму веде iOS, а кадри дає CADisplayLink
}
