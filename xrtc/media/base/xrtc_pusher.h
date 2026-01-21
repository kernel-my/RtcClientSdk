#ifndef XRTCSDK_XRTC_MEDIA_BASE_XRTC_PUSHER_H_
#define XRTCSDK_XRTC_MEDIA_BASE_XRTC_PUSHER_H_

#include <rtc_base/thread.h>

#include "xrtc/xrtc.h"
#include "xrtc/media/base/media_chain.h"

namespace xrtc
{

    class XRTC_API XRTCPusher
    {
    public:
        void StartPush(const std::string &url);
        void StopPush();
        void Destroy();

        std::string Url() { return url_; }

    private:
        XRTCPusher(IAudioSource *audio_source, IVideoSource *video_source); // 不应许外部创建，只能XRTCEngine来创建
        ~XRTCPusher();

        friend class XRTCEngine; // 设置成友元类，访问私有方法

    private:
        IAudioSource *audio_source_; // 传入音频源
        IVideoSource *video_source_; // 传入视频源
        std::string url_;
        rtc::Thread *current_thread_;
        std::unique_ptr<MediaChain> media_chain_;
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_MEDIA_BASE_XRTC_PUSHER_H_