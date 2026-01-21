#ifndef XRTCSDK_XRTC_MEDIA_SOURCE_XRTC_VIDEO_SOURCE_H_
#define XRTCSDK_XRTC_MEDIA_SOURCE_XRTC_VIDEO_SOURCE_H_

#include "xrtc/xrtc.h"
#include "xrtc/media/base/media_chain.h"

namespace xrtc
{

    class OutPin;
    // 这个类是抽象摄像头的类，会把摄像头包装成VideoSource，把他添加到摄像头的AddConsumer，就能回调OnFrame拿到数据
    class XRTCVideoSource : public IXRTCConsumer, // 只输出不输入
                            public MediaObject
    {
    public:
        XRTCVideoSource();
        ~XRTCVideoSource() override;

        // MediaObject
        bool Start() override;
        void Stop() override;
        std::vector<InPin *> GetAllInPins() override
        {
            return std::vector<InPin *>(); // 只有输出，所以返回空
        }

        std::vector<OutPin *> GetAllOutPins()
        {
            return std::vector<OutPin *>({out_pin_.get()});
        }

        // IXRTCConsumer
        void OnFrame(std::shared_ptr<MediaFrame> frame) override;

    private:
        std::unique_ptr<OutPin> out_pin_;
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_MEDIA_SOURCE_XRTC_VIDEO_SOURCE_H_