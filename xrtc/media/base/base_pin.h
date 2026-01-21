#ifndef XRTCSDK_XRTC_MEDIA_BASE_BASE_PIN_H_
#define XRTCSDK_XRTC_MEDIA_BASE_BASE_PIN_H_

#include <memory>
#include "xrtc/media/base/media_frame.h"

namespace xrtc
{

    class MediaObject;

    class BasePin // 所有pin的基类
    {
    public:
        BasePin(MediaObject *obj) : obj_(obj) {}
        virtual ~BasePin() {}

        MediaObject *GetMediaObject() { return obj_; }
        void set_format(const MediaFormat &fmt) { fmt_ = fmt; }
        MediaFormat format() { return fmt_; }

        virtual void PushMediaFrame(std::shared_ptr<MediaFrame> frame) = 0; // 传递音视频的数据流，需要子类实现

    protected:
        MediaObject *obj_;
        MediaFormat fmt_; // 链接是有条件的，音频只能链接音频，不能链接视频
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_MEDIA_BASE_BASE_PIN_H_