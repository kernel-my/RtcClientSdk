#include "xrtc/rtc/modules/rtp_rtcp/rtp_rtcp_impl.h"

#include <rtc_base/thread.h>
#include <rtc_base/task_utils/to_queued_task.h> //把一个lamba表达式转换成webrtc to_queued
#include <rtc_base/time_utils.h>


namespace xrtc
{

    ModuleRtpRtcpImpl::ModuleRtpRtcpImpl(
        const RtpRtcpInterface::Configuration &config) : config_(config),
                                                         rtcp_sender_(config, [=](webrtc::TimeDelta duration)
                                                                      { ScheduleNextRtcpSend(duration); }),
                                                         rtcp_receiver_(config)
    {
       
    }

    ModuleRtpRtcpImpl::~ModuleRtpRtcpImpl()
    {
    }

    void ModuleRtpRtcpImpl::UpdateRtpStats(std::shared_ptr<RtpPacketToSend> packet,
                                           bool is_rtx, bool is_retransmit)
    {
        StreamDataCounter *stream_counter = is_rtx ? &rtx_rtp_stats_ : &rtp_stats_;

        RtpPacketCounter counter(*packet);
        if (is_retransmit)
        {
            stream_counter->retransmitted.Add(counter);
        }

        stream_counter->transmmited.Add(counter);
    }

    void ModuleRtpRtcpImpl::SetRTCPStatus(webrtc::RtcpMode mode)
    {
        rtcp_sender_.SetRTCPStatus(mode);
    }

    void ModuleRtpRtcpImpl::SetSendingStatus(bool sending)
    {
        rtcp_sender_.SetSendingStatus(sending);
    }

    void ModuleRtpRtcpImpl::OnSendingRtpFrame(uint32_t rtp_timestamp,
                                              int64_t capture_time_ms,
                                              bool forced_report) // forced_report是否是关键帧
    {
        absl::optional<webrtc::Timestamp> capture_time;
        if (capture_time_ms > 0)
        {
            capture_time = webrtc::Timestamp::Millis(capture_time_ms);
        }

        rtcp_sender_.SetLastRtpTimestamp(rtp_timestamp, capture_time);

        if (rtcp_sender_.TimeToSendRTCPPacket(forced_report)) // 如果是关键帧，提前发送RTCP
        {
            rtcp_sender_.SendRTCP(GetFeedbackState(), kRtcpReport);
        }
    }

    void ModuleRtpRtcpImpl::IncomingRtcpPacket(rtc::ArrayView<const uint8_t> packet)
    {
        rtcp_receiver_.IncomingRtcpPacket(packet);
    }

    void ModuleRtpRtcpImpl::ScheduleNextRtcpSend(webrtc::TimeDelta duration)
    {
        if (duration.IsZero())
        {
            MaybeSendRTCP();
        }
        else
        {
            webrtc::Timestamp execute_time = config_.clock->CurrentTime() + duration; // 拿到间隔时间
            ScheduleMaybeSendRtcpAtOrAfterTimestamp(execute_time, duration);
        }
    }

    void ModuleRtpRtcpImpl::MaybeSendRTCP()
    {
        if (rtcp_sender_.TimeToSendRTCPPacket()) // 一旦我们变更了时间，前面的定时器还是会按照延迟的时间去执行，时间做出了变化，这个条件可能不满足，就不会执行发送rtcp的动作
        {
            rtcp_sender_.SendRTCP(GetFeedbackState(), RTCPPacketType::kRtcpReport);
        }
    }

    static int DelayMillisForDuration(webrtc::TimeDelta duration) // 把webrtc::TimeDelta duration转换成毫秒的方法
    {
        return (duration.us() + rtc::kNumMillisecsPerSec - 1) / rtc::kNumMicrosecsPerMillisec;
    }

    void ModuleRtpRtcpImpl::ScheduleMaybeSendRtcpAtOrAfterTimestamp(
        webrtc::Timestamp execute_time,
        webrtc::TimeDelta duration)
    {
        // 延迟调用   task_safety_被释放，定时器就不在工作
        rtc::Thread::Current()->PostDelayedTask(webrtc::ToQueuedTask(task_safety_, [=]()
                                                                     {
                                                                         webrtc::Timestamp now = config_.clock->CurrentTime();
                                                                         if (now >= execute_time) //时间到了，直接发送
                                                                         {
                                                                             MaybeSendRTCP();
                                                                             return;
                                                                         }

                                                                         ScheduleMaybeSendRtcpAtOrAfterTimestamp(execute_time, execute_time - now); }), // 时间没到继续循环调用
                                                DelayMillisForDuration(duration));
    }

    RTCPSender::FeedbackState ModuleRtpRtcpImpl::GetFeedbackState() // 发送包的个数和发送的字节数的统计
    {
        RTCPSender::FeedbackState feedback_state;
        if (!config_.receiver_only)
        {
            feedback_state.packets_sent = rtp_stats_.transmmited.packets +
                                          rtx_rtp_stats_.transmmited.packets;
            feedback_state.media_bytes_sent = rtp_stats_.transmmited.payload_bytes + rtx_rtp_stats_.transmmited.payload_bytes;
        }

        return feedback_state;
    }

} // namespace xrtc