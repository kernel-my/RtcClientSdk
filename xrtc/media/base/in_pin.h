#ifndef XRTCSDK_XRTC_MEDIA_BASE_IN_PIN_H_
#define XRTCSDK_XRTC_MEDIA_BASE_IN_PIN_H_

#include "xrtc/media/base/base_pin.h"

namespace xrtc
{

    class OutPin;

    class InPin : public BasePin
    {
    public:
        InPin() = delete;                 // 不应许这种构造
        explicit InPin(MediaObject *obj); // 显示构造
        ~InPin() override;

        bool Accept(OutPin *out_pin); // 是否接受一个out_pin的链接

        // BasePin
        void PushMediaFrame(std::shared_ptr<MediaFrame> frame) override;

    private:
        OutPin *out_pin_ = nullptr; // InPin和OutPin需要链接到一起所以要持有out_pin_
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_MEDIA_BASE_IN_PIN_H_