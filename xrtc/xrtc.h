#ifndef XRTCSDK_XRTC_XRTC_H_
#define XRTCSDK_XRTC_XRTC_H_

#ifdef XRTC_STATIC
#define XRTC_API
#else
#ifdef XRTC_API_EXPORT
#if defined(_MSC_VER)
#define XRTC_API __declspec(dllexport)
#else
#define XRTC_API
#endif
#else
#if defined(_MSC_VER)
#define XRTC_API __declspec(dllimport)
#else
#define XRTC_API
#endif
#endif
#endif

#include <string>
#include <memory>

namespace xrtc
{

    class MediaFrame;
    class XRTCRender;
    class XRTCPreview;
    class XRTCPusher;

    enum class XRTCError
    {
        kNoErr = 0,
        kVideoCreateCaptureErr = -1000,
        kVideoNoCapabilitiesErr,
        kVideoNoBestCapabilitiesErr,
        kVideoStartCaptureErr,
        kPreviewNoVideoSourceErr,
        kChainConnectErr,
        kChainStartErr,
        kPushNoMediaSourceErr,
        kPushInvalidUrlErr,
        kPushRequestOfferErr,
        kPushIceConnectionErr,
        kNoAudioDeviceErr,
        kAudioNotFoundErr,
        kAudioSetRecordingDeviceErr,
        kAudioInitRecordingErr,
        kAudioStartRecordingErr,
    };

    class IXRTCConsumer // 抛出视频源采集的数据
    {
    public:
        virtual ~IXRTCConsumer() {}
        virtual void OnFrame(std::shared_ptr<MediaFrame> frame) = 0;
    };

    class IMediaSource
    {
    public:
        virtual ~IMediaSource() {} // 父类要定义成虚析构函数，否则子类无法调用

        virtual void Start() = 0;
        virtual void Setup(const std::string &json_config) = 0;
        virtual void Stop() = 0;
        virtual void Destroy() = 0;
        virtual void AddConsumer(IXRTCConsumer *consumer) = 0;    // 添加一个视频源的消费者
        virtual void RemoveConsumer(IXRTCConsumer *consumer) = 0; // 移出一个视频源的消费者
    };

    class IAudioSource : public IMediaSource
    {
    };

    class IVideoSource : public IMediaSource
    {
    };

    class XRTC_API XRTCEngineObserver // 给低层的回调
    {
    public:
        virtual void OnVideoSourceSuccess(IVideoSource *) {}
        virtual void OnVideoSourceFailed(IVideoSource *, XRTCError) {}
        virtual void OnAudioSourceSuccess(IAudioSource *) {}
        virtual void OnAudioSourceFailed(IAudioSource *, XRTCError) {}
        virtual void OnPreviewSuccess(XRTCPreview *) {}
        virtual void OnPreviewFailed(XRTCPreview *, XRTCError) {}
        virtual void OnPushSuccess(XRTCPusher *) {}
        virtual void OnPushFailed(XRTCPusher *, XRTCError) {}
        virtual void OnNetworkInfo(int64_t rtt_ms, int32_t packets_lost,
                                   uint8_t fraction_lost, uint32_t jitter) {}
    };

    class XRTC_API XRTCEngine
    {
    public:
        static void Init(XRTCEngineObserver *observer);
        // 视频设备
        static uint32_t GetCameraCount();
        static int32_t GetCameraInfo(int index, std::string &device_name,
                                     std::string &device_id);
        static IVideoSource *CreateCamSource(const std::string &cam_id);
        // 音频设备
        static int16_t GetMicCount();
        static int32_t GetMicInfo(int index, std::string &mic_name, std::string &mic_guid);
        static IAudioSource *CreateMicSource(const std::string &mic_id);

        static XRTCRender *CreateRender(void *canvas);
        static XRTCPreview *CreatePreview(IVideoSource *video_source, XRTCRender *render);
        static XRTCPusher *CreatePusher(IAudioSource *audio_source, IVideoSource *video_source); // 创建push
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_XRTC_H_