#include "xrtc/media/source/xrtc_video_source.h"

#include <rtc_base/logging.h>

#include "xrtc/media/base/out_pin.h"

namespace xrtc
{

    XRTCVideoSource::XRTCVideoSource() : out_pin_(std::make_unique<OutPin>(this)) // 初始化OutPin
    {
        MediaFormat fmt;
        fmt.media_type = MainMediaType::kMainTypeVideo;
        fmt.sub_fmt.video_fmt.type = SubMediaType::kSubTypeI420;
        out_pin_->set_format(fmt); // 参数设置到out_pin_
    }

    XRTCVideoSource::~XRTCVideoSource()
    {
    }

    bool XRTCVideoSource::Start()
    {
        return true;
    }

    void XRTCVideoSource::Stop()
    {
        RTC_LOG(LS_INFO) << "XRTCVideoSource Stop";
    }

    void XRTCVideoSource::OnFrame(std::shared_ptr<MediaFrame> frame)
    {
        if (out_pin_)
        {
            out_pin_->PushMediaFrame(frame); // 会把拿到的数据通过out_pin push到链条中
        }
    }

} // namespace xrtc