#import <Foundation/Foundation.h>
NS_ASSUME_NONNULL_BEGIN
typedef NSDictionary * _Nonnull (^BloomReadRequest)(id _Nullable token,id _Nullable request);
FOUNDATION_EXPORT NSArray<NSDictionary<NSString *, NSString *> *> *BloomScenes(void);
FOUNDATION_EXPORT BOOL BloomLoad(void);
FOUNDATION_EXPORT BOOL BloomAccept(NSXPCConnection *connection, id catalog, BloomReadRequest inspect);
FOUNDATION_EXPORT int BloomProbe(id catalog);
NS_ASSUME_NONNULL_END
