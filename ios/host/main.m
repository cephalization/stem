// The whole native side of stem on iOS: one window holding the `ui` package's
// BloodViewController, which draws everything and calls the `blood_ios_*` exports in
// libstem.a. There is no storyboard and no Xcode project; `scripts/ios` compiles this.
#import <UIKit/UIKit.h>
#import "BloodViewController.h"

// `-StemTaps "x,y;x,y"` at launch plays those taps (in points, relative to the Blood
// surface) through the surface's own touch handlers, one every 1.5 s, and logs the audio
// counters after each. A step written `=text` types that text into the system text field
// the surface keeps for the keyboard, as if it had been typed there. It is how `scripts/ios` checks touch without a finger: `simctl`
// cannot tap. The touches are objects of this class rather than ones UIKit delivered.
@interface StemTouch : UITouch
@property(nonatomic) CGPoint at;
@end
@implementation StemTouch
- (CGPoint)locationInView:(UIView *)view { (void)view; return _at; }
@end

uint64_t stem_audio_played(void);
uint64_t stem_audio_underruns(void);

static void playTaps(UIView *surface, NSArray<NSString *> *taps, NSUInteger i) {
    if (i >= taps.count) return;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1.5 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        if ([taps[i] hasPrefix:@"="]) {
            UITextField *field = [surface valueForKey:@"input"];
            field.text = [taps[i] substringFromIndex:1];
            [NSNotificationCenter.defaultCenter postNotificationName:UITextFieldTextDidChangeNotification object:field];
            NSLog(@"stem typed %@ (keyboard %s)", field.text, field.isFirstResponder ? "up" : "down");
            playTaps(surface, taps, i + 1);
            return;
        }
        NSArray<NSString *> *xy = [taps[i] componentsSeparatedByString:@","];
        StemTouch *touch = [[StemTouch alloc] init];
        touch.at = CGPointMake(xy.firstObject.doubleValue, xy.lastObject.doubleValue);
        NSSet *set = [NSSet setWithObject:touch];
        [surface touchesBegan:set withEvent:nil];
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.08 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            [surface touchesEnded:set withEvent:nil];
            NSLog(@"stem tap %.0f,%.0f in %.0fx%.0f; audio played=%llu underruns=%llu", touch.at.x, touch.at.y,
                  surface.bounds.size.width, surface.bounds.size.height, stem_audio_played(), stem_audio_underruns());
            playTaps(surface, taps, i + 1);
        });
    });
}

@interface StemScene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic) UIWindow *window;
@end

@implementation StemScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    (void)session; (void)options;
    if (![scene isKindOfClass:UIWindowScene.class]) return;
    NSURL *dir = [NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject;
    [NSFileManager.defaultManager createDirectoryAtURL:dir withIntermediateDirectories:YES attributes:nil error:nil];
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController = [[BloodViewController alloc] initWithSnapshotURL:[dir URLByAppendingPathComponent:@"stem.snapshot"]];
    self.window.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    [self.window makeKeyAndVisible];
    NSString *taps = [NSUserDefaults.standardUserDefaults stringForKey:@"StemTaps"];
    if (taps.length) playTaps(self.window.rootViewController.view.subviews.firstObject, [taps componentsSeparatedByString:@";"], 0);
}
@end

@interface StemApp : UIResponder <UIApplicationDelegate>
@end

@implementation StemApp
- (UISceneConfiguration *)application:(UIApplication *)application configurationForConnectingSceneSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    (void)application; (void)options;
    UISceneConfiguration *c = [[UISceneConfiguration alloc] initWithName:@"stem" sessionRole:session.role];
    c.delegateClass = StemScene.class;
    return c;
}
@end

int main(int argc, char **argv) {
    @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(StemApp.class)); }
}
