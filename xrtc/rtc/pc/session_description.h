#ifndef XRTCSDK_XRTC_RTC_PC_SESSION_DESCRIPTION_H_
#define XRTCSDK_XRTC_RTC_PC_SESSION_DESCRIPTION_H_

#include <string>
#include <vector>
#include <memory>

#include <api/media_types.h>
#include <ice/candidate.h>
#include <ice/ice_credentials.h>

#include "xrtc/rtc/pc/codec_info.h"
#include "xrtc/rtc/pc/stream_params.h"

namespace xrtc
{

    enum class SdpType
    {
        kOffer,
        kAnswer,
    };

    enum class RtpDirection // 添加传输方向
    {
        kSendRecv,
        kSendOnly,
        kRecvOnly,
        kInactive,
    };

    class ContentGroup // 解析出分组，例如bunder
    {
    public:
        ContentGroup(const std::string &semantics) : semantics_(semantics) {}
        ~ContentGroup() {}

        std::string semantics() const { return semantics_; }
        const std::vector<std::string> &content_names() const { return content_names_; } // 将那些content_name分到一组
        void AddContentName(const std::string &content_name);
        bool HasContentName(const std::string &content_name); // 判断这个分组里面已经有了content_name

    private:
        std::string semantics_;                  // 分组的语意，也就是这个分组代表什么
        std::vector<std::string> content_names_; // 你需要对那些name分组，例如M行，传输的媒体名字有哪些
    };

    class TransportDescription // 传输相关的描述符
    {
    public:
        std::string mid;
        std::string ice_ufrag; // 由于这里没有开启dtls所以只定义这两个
        std::string ice_pwd;
    };

    class MediaContentDescription // 描述m行的类
    {
    public:
        virtual ~MediaContentDescription() {}
        virtual webrtc::MediaType type() = 0; // 类型
        virtual std::string mid() = 0;

        const std::vector<std::shared_ptr<CodecInfo>> &codecs()
        {
            return codecs_;
        }

        const std::vector<ice::Candidate> &candidates()
        {
            return candidates_;
        }

        void AddCandidate(const ice::Candidate &c)
        {
            candidates_.push_back(c);
        }

        RtpDirection direction() { return direction_; }
        void set_direction(RtpDirection direction) { direction_ = direction; }

        bool rtcp_mux() { return rtcp_mux_; }
        void set_rtcp_mux(bool value) { rtcp_mux_ = value; }

        const std::vector<StreamParams> &streams() { return send_streams_; }
        void AddStream(const StreamParams &stream)
        {
            send_streams_.push_back(stream);
        }

    protected:
        std::vector<ice::Candidate> candidates_;
        std::vector<std::shared_ptr<CodecInfo>> codecs_;
        RtpDirection direction_ = RtpDirection::kInactive;
        bool rtcp_mux_ = true;
        std::vector<StreamParams> send_streams_;
    };

    class AudioContentDescription : public MediaContentDescription
    {
    public:
        AudioContentDescription();

        webrtc::MediaType type() override { return webrtc::MediaType::AUDIO; }
        std::string mid() override { return "audio"; }
    };

    class VideoContentDescription : public MediaContentDescription
    {
    public:
        VideoContentDescription();

        webrtc::MediaType type() override { return webrtc::MediaType::VIDEO; }
        std::string mid() override { return "video"; }
    };

    class SessionDescription
    {
    public:
        SessionDescription(SdpType type);
        ~SessionDescription();

        const std::vector<std::shared_ptr<MediaContentDescription>> &contents()
        {
            return contents_;
        }

        void AddContent(std::shared_ptr<MediaContentDescription> content) // 添加m行
        {
            contents_.push_back(content);
        }

        const ContentGroup *GetGroupByName(const std::string &name);
        void AddGroup(const ContentGroup &group) // 添加ContentGroup
        {
            content_groups_.push_back(group);
        }

        std::shared_ptr<TransportDescription> GetTransportInfo(const std::string transport_name);
        void AddTransportInfo(std::shared_ptr<TransportDescription> td);
        void AddTransportInfo(const std::string &mid, const ice::IceParameters &ice_param);

        bool IsBundle(const std::string &mid);
        std::string GetFirstBundleId();

        std::string ToString();

    private:
        SdpType sdp_type_;                                                  // 要么是offer,要么是answer
        std::vector<std::shared_ptr<MediaContentDescription>> contents_;    // 保存m行
        std::vector<ContentGroup> content_groups_;                          // 保存很多分组
        std::vector<std::shared_ptr<TransportDescription>> transport_info_; // 保存传输相关
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_PC_SESSION_DESCRIPTION_H_