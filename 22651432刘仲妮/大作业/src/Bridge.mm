#import "Bridge.hpp"
#import "Film.hpp"
#import <Cocoa/Cocoa.h>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <cstring>
using namespace town;
namespace {
// One renderer per application. All UI and native calls run on the main thread.
Bridge* engine;
Film* movie;
using Numbers = NSArray<NSNumber*>;
using std::runtime_error;
using std::vector;
struct Args {
    JSContextRef context;
    size_t count;
    const JSValueRef* items;
    JSValueRef at(int n) const {
        if (n < 0 || n >= int(count))
            throw runtime_error("Missing argument");
        return items[n];
    }
    int num(int i) const {
        double d = JSValueToNumber(context, at(i), nullptr);
        if (!std::isfinite(d) || std::abs(d) > 2147483646)
            throw runtime_error("Invalid integer argument");
        return int(d);
    }
    template <typename T> std::span<T> array(int i) const {
        auto a = at(i);
        auto kind = JSValueGetTypedArrayType(context, a, nullptr);
        if constexpr (std::is_same_v<T, float>) {
            if (kind != kJSTypedArrayTypeFloat32Array)
                throw runtime_error("Expected a Float32Array");
        } else if constexpr (std::is_same_v<T, uint32_t>) {
            if (kind != kJSTypedArrayTypeUint32Array)
                throw runtime_error("Expected indices");
        } else {
            if (kind != kJSTypedArrayTypeUint8ClampedArray && kind != kJSTypedArrayTypeUint8Array)
                throw runtime_error("Expected RGBA bytes");
        }
        const auto obj = JSValueToObject(context, a, nullptr);
        const auto size = JSObjectGetTypedArrayLength(context, obj, nullptr);
        const auto offset = JSObjectGetTypedArrayByteOffset(context, obj, nullptr);
        if (!size)
            return {};
        auto* ptr = static_cast<unsigned char*>(JSObjectGetTypedArrayBytesPtr(context, obj, nullptr));
        if (!ptr)
            throw runtime_error("Detached buffer");
        return {reinterpret_cast<T*>(ptr + offset), size};
    }
    std::span<float> floats(int i) const { return array<float>(i); }
};
JSValueRef dispatch(JSContextRef ctx, JSObjectRef, JSObjectRef, size_t count, const JSValueRef args[],
                    JSValueRef* ex) {
    try {
        Args a{ctx, count, args};
        auto& stage = engine->renderer;
        int op = a.num(0), id = a.num(1);
        switch (op) {
        case 0:
            stage.shape(id, a.num(2), a.floats(3));
            break;
        case 1:
            stage.custom(id, a.floats(2), a.floats(3), a.floats(4), a.array<uint32_t>(5));
            break;
        case 2:
            stage.release(id, false);
            break;
        case 3:
            stage.texture(id, a.num(2), a.num(3), a.array<uint8_t>(4), a.num(5) != 0);
            break;
        case 4:
            stage.release(id, true);
            break;
        case 5:
            stage.draw(a.floats(3), id, a.num(2), a.array<uint8_t>(4));
            break;
        case 6:
            return JSValueMakeNumber(ctx, stage.intersect(id, a.floats(2)));
        case 7:
            stage.bounds(id, a.floats(2), a.floats(3));
            break;
        case 8:
            return JSValueMakeNumber(ctx, [movie read:a.array<uint8_t>(2)]);
        default:
            throw runtime_error("Invalid scene command");
        }
        return JSValueMakeUndefined(ctx);
    } catch (const std::exception& e) {
        ++engine->failures;
        auto s = JSStringCreateWithUTF8CString(e.what());
        *ex = JSValueMakeString(ctx, s);
        JSStringRelease(s);
        return JSValueMakeUndefined(ctx);
    }
}
template <class T> NSArray* values(const T& data) {
    auto array = [NSMutableArray arrayWithCapacity:data.size()];
    for (auto value : data)
        [array addObject:@(value)];
    return array;
}
double field(Numbers* a, NSUInteger i) {
    return [a[i] doubleValue];
}
NSString* saveName(NSString* key) {
    if ([key isEqual:@"sixteen-town-settings-v1"])
        return @"settings.json";
    if ([key isEqual:@"sixteen-town-v1"])
        return @"slot-1.json";
    if ([key hasPrefix:@"sixteen-town-v1:slot:"]) {
        long long slot = [[key substringFromIndex:[@"sixteen-town-v1:slot:" length]] longLongValue];
        if (slot >= 2)
            return [NSString stringWithFormat:@"slot-%lld.json", slot];
    }
    return nil;
}
} // namespace
Bridge::Bridge(const std::filesystem::path& root, const std::filesystem::path& dir, bool test, bool low)
    : renderer(root / "shaders", low ? 0 : 1), testing(test), storage(dir) {
    engine = this;
    movie = [[Film alloc]
        initWithFile:[NSString stringWithUTF8String:(root / "game" / "assets" / "welcome.mp4").c_str()]];
    std::filesystem::create_directories(storage);
}
void Bridge::bind(JSContext* ctx) {
    JSGlobalContextRef c = ctx.JSGlobalContextRef;
    JSStringRef key = JSStringCreateWithUTF8CString("nativeScene");
    auto f = JSObjectMakeFunctionWithCallback(c, key, dispatch);
    JSObjectSetProperty(c, JSContextGetGlobalObject(c), key, f, kJSPropertyAttributeReadOnly, nullptr);
    JSStringRelease(key);
    ctx[@"nativeTest"] = @(testing);
    ctx[@"nativeMovie"] = ^(int op, bool muted) {
      [movie command:op muted:muted];
    };
    ctx[@"nativeError"] = ^(NSString* s) {
      engine->failures++;
      fprintf(stderr, "Script: %s\n", s.UTF8String);
    };
    ctx[@"nativeTrace"] = ^(NSString* s) {
      fprintf(stderr, "%s\n", s.UTF8String);
    };
    ctx[@"nativeCalendar"] = ^NSDictionary*(double minutes) {
      auto d = dateAt(minutes);
      return @{
          @"day" : @(d.day),
          @"hour" : @(d.hour),
          @"season" : @(d.season),
          @"date" : @(d.date),
          @"feast" : @(d.festival),
          @"weather" : @(d.weather),
          @"wet" : @(d.wet),
          @"next" : @(d.next)
      };
    };
    ctx[@"nativeRelation"] = ^NSDictionary*(double visits, double gifts, double shared) {
      Relation r(visits, gifts, shared);
      return @{@"score" : @(r.score), @"left" : @(r.remaining), @"friend" : @(r.friends)};
    };
    ctx[@"nativePool"] = ^NSArray*(int place, int h, bool wet, int weather, int s) {
      return values(fishPool(place, h, wet, weather, s));
    };
    ctx[@"nativeReel"] = ^NSArray*(double power, double alarm, double progress, double elapsed, double dt,
                                   int fish, bool pull, bool tutorial, bool buddy) {
      Bite state{power, alarm, progress};
      state.reel(dt, elapsed, fish, pull, tutorial, buddy);
      return @[ @(state.power), @(state.alarm), @(state.progress), @(state.balanced), @(state.lost) ];
    };
    ctx[@"nativeHarvest"] = ^NSArray*(Numbers* snapshot, bool ripeOnly) {
      if (snapshot.count % 6 || snapshot.count > 6 * 256)
          return @[];
      vector<Bed> beds;
      for (NSUInteger i = 0; i < snapshot.count; i += 6) {
          beds.push_back({{field(snapshot, i), field(snapshot, i + 1)},
                          snapshot[i + 2].intValue,
                          snapshot[i + 3].boolValue,
                          snapshot[i + 4].boolValue,
                          snapshot[i + 5].boolValue});
      }
      return values(yields(beds, ripeOnly));
    };
    ctx[@"nativeFestival"] = ^NSDictionary*(int command, int selection) {
      auto& game = engine->festival;
      using Result = Festival::Result;
      Result result = Result::None;
      if (command == 0)
          game.start(selection);
      if (command == 1)
          game.endPreview();
      if (command == 2)
          result = game.pick(selection);
      return @{
          @"ids" : values(game.pairs),
          @"weights" : values(game.weights),
          @"seq" : values(game.fireworks),
          @"target" : @(game.target),
          @"sum" : @(game.total),
          @"done" : @(game.round),
          @"at" : @(game.step),
          @"turned" : @(game.turned),
          @"matched" : @(game.matched),
          @"selected" : @(game.selected),
          @"lock" : @(game.preview),
          @"won" : @(game.won),
          @"ignored" : @(result == Result::None),
          @"replay" : @(result == Result::Replay),
          @"miss" : @(result == Result::Miss),
          @"wrong" : @(result == Result::WrongSize)
      };
    };
    ctx[@"nativeField"] = ^bool(int stage, bool tilled, int action) {
      return canTend(stage, tilled, action);
    };
    ctx[@"nativeOven"] = ^double(int i, double t) {
      return Recipe::heat(i, t);
    };
    ctx[@"nativeTarget"] = ^double(int i) {
      return Recipe::target(i);
    };
    ctx[@"nativeGrade"] = ^int(double heat, double middle) {
      return Recipe::grade(heat, middle);
    };
    ctx[@"nativePlate"] =
        ^NSArray*(int ingredients, int cooked, int food, int leaves, int best, int grade) {
          return values(Recipe::finish(ingredients, cooked, food, leaves, best, grade));
        };
    ctx[@"nativeWalk"] =
        ^NSArray*(int id, double x, double z, double rot, double dx, double dz, double speed, double dt) {
          auto it = engine->maps.find(id);
          if (it == engine->maps.end())
              return @[];
          auto m = town::move(it->second, {x, z}, rot, dx, dz, speed, dt);
          return @[ @(m.position.x), @(m.position.z), @(m.rotation), @(m.travel) ];
        };
    ctx[@"nativeResident"] = ^NSArray*(int id, int i, Numbers* a, int flags) {
      auto it = engine->maps.find(id);
      if (it == engine->maps.end() || a.count != 10)
          return @[];
      Stop stop{{field(a, 0), field(a, 1)},
                {field(a, 2), field(a, 3)},
                {field(a, 4), field(a, 5)},
                i,
                field(a, 6),
                field(a, 7),
                field(a, 8),
                field(a, 9),
                bool(flags & 1),
                bool(flags & 2),
                bool(flags & 4),
                bool(flags & 8),
                bool(flags & 16),
                bool(flags & 32)};
      auto v = engine->schedules[id].sample(it->second, stop);
      return @[ @(v.position.x), @(v.position.z), @(v.angle), @(v.speed), @(v.travelling) ];
    };
    ctx[@"nativeDay"] = ^NSArray*(double minutes) {
      auto a = climate(minutes);
      return @[ @(a.hour), @(a.day), @(a.light), @(a.night), @(a.orange) ];
    };
    ctx[@"nativeSkip"] = ^double(double m, int s) {
      return nextTime(m, s);
    };
    ctx[@"nativeCrop"] = ^NSArray*(double duration, double elapsed) {
      auto s = growth(duration, elapsed);
      return @[ @(s.stage), @(s.left) ];
    };
    ctx[@"nativeGait"] = ^NSArray*(double phase, double amount, double speed, double dt) {
      Gait g{phase, amount};
      g.update(speed, dt);
      return @[ @(g.phase), @(g.amount) ];
    };
    ctx[@"nativePose"] =
        ^NSArray*(double t, double walk, double wave, double step, bool horse, double response,
                  double lively, double phase, double tilt, double spread, double stride, bool holding) {
          return values(animate({t, walk, wave, step, double(horse), response, lively, phase, tilt, spread,
                                 stride, double(holding)}));
        };
    ctx[@"nativeMap"] = ^int(Numbers* b, Numbers* w, Numbers* roads) {
      if (b.count != 5 || w.count % 7 || roads.count % 5)
          return -1;
      vector<Wall> obstacles;
      vector<Road> surface;
      for (NSUInteger i = 0; i < w.count; i += 7)
          obstacles.push_back({field(w, i), field(w, i + 1), field(w, i + 2), field(w, i + 3),
                               field(w, i + 4), field(w, i + 5), field(w, i + 6)});
      for (NSUInteger i = 0; i < roads.count; i += 5)
          surface.push_back({field(roads, i), field(roads, i + 1), field(roads, i + 2), field(roads, i + 3),
                             field(roads, i + 4)});
      Bounds limits{field(b, 0), field(b, 1), field(b, 2), field(b, 3)};
      if (!(limits.x1 < limits.x2 && limits.z1 < limits.z2 && limits.x2 - limits.x1 < 350 &&
            limits.z2 - limits.z1 < 350))
          return -1;
      int id = ++engine->serial;
      engine->maps.try_emplace(id, limits, field(b, 4), std::move(obstacles), surface);
      return id;
    };
    ctx[@"nativeFreeMap"] = ^(int id) {
      engine->schedules.erase(id);
      engine->maps.erase(id);
    };
    ctx[@"nativeClear"] = ^bool(int id, double x, double z) {
      auto a = engine->maps.find(id);
      return a != engine->maps.end() && a->second.clear({x, z});
    };
    ctx[@"nativeStraight"] = ^bool(int id, double x, double z, double u, double v) {
      auto a = engine->maps.find(id);
      return a != engine->maps.end() && a->second.straight({x, z}, {u, v});
    };
    ctx[@"nativeRoute"] = ^NSArray*(int id, double x, double z, double u, double v, bool prefer) {
      auto a = engine->maps.find(id);
      if (a == engine->maps.end())
          return @[];
      auto out = [NSMutableArray array];
      for (auto p : a->second.path({x, z}, {u, v}, prefer))
          [out addObject:@{@"x" : @(p.x), @"z" : @(p.z)}];
      return out;
    };
    // The directory is fixed by the host. No paths from story scripts are accepted.
    NSString* dir = [NSString stringWithUTF8String:storage.c_str()];
    // Only a photo produced by the local camera can be passed to the save panel.
    ctx[@"nativeExport"] = ^(NSString* filename, NSString* url) {
      NSString* prefix = @"data:image/jpeg;base64,";
      if (![url hasPrefix:prefix] || url.length > 8 * 1024 * 1024)
          return;
      NSData* data = [[NSData alloc] initWithBase64EncodedString:[url substringFromIndex:prefix.length]
                                                         options:0];
      if (data.length < 3 || std::memcmp(data.bytes, "\xff\xd8\xff", 3) != 0)
          return;
      if (engine->testing) {
          if (![data writeToFile:[dir stringByAppendingPathComponent:@"test.jpg"] atomically:YES])
              ++engine->failures;
          return;
      }
      NSSavePanel* panel = [NSSavePanel savePanel];
      panel.nameFieldStringValue = filename.lastPathComponent;
      panel.canCreateDirectories = YES;
      [panel beginWithCompletionHandler:^(NSModalResponse result) {
        if (result != NSModalResponseOK)
            return;
        NSError* err = nil;
        if (![data writeToURL:panel.URL options:NSDataWritingAtomic error:&err])
            [NSApp presentError:err];
      }];
    };
    if (testing) {
        ctx[@"nativeExportMatches"] = ^bool(NSString* dataURL) {
          NSData* bytes = [NSData dataWithContentsOfFile:[dir stringByAppendingPathComponent:@"test.jpg"]];
          if (!bytes || bytes.length < 3)
              return false;
          NSString* url =
              [@"data:image/jpeg;base64," stringByAppendingString:[bytes base64EncodedStringWithOptions:0]];
          return [url isEqualToString:dataURL];
        };
    }
    ctx[@"nativeRead"] = ^id(NSString* k) {
      auto name = saveName(k);
      if (!name)
          return NSNull.null;
      return [NSString stringWithContentsOfFile:[dir stringByAppendingPathComponent:name]
                                       encoding:NSUTF8StringEncoding
                                          error:nil]
                 ?: (id)NSNull.null;
    };
    ctx[@"nativeWrite"] = ^bool(NSString* k, NSString* raw) {
      auto name = saveName(k);
      if (!name || !raw || raw.length > 32 * 1024 * 1024)
          return false;
      return [raw writeToFile:[dir stringByAppendingPathComponent:name]
                   atomically:YES
                     encoding:NSUTF8StringEncoding
                        error:nil];
    };
    ctx[@"nativeKeys"] = ^NSArray*() {
      auto keys = [NSMutableArray array];
      for (NSString* file in [NSFileManager.defaultManager contentsOfDirectoryAtPath:dir error:nil]) {
          if (![file hasPrefix:@"slot-"] || ![file hasSuffix:@".json"])
              continue;
          long long slot = [[file substringFromIndex:5] longLongValue];
          if (slot > 1)
              [keys addObject:[NSString stringWithFormat:@"sixteen-town-v1:slot:%lld", slot]];
      }
      return keys;
    };
}
