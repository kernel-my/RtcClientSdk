#ifndef XRTCSDK_XRTC_RTC_PC_RTP_TRANSPORT_CONTROLLER_SEND_H_
#define XRTCSDK_XRTC_RTC_PC_RTP_TRANSPORT_CONTROLLER_SEND_H_

#include <system_wrappers/include/clock.h>

#include "xrtc/rtc/modules/rtp_rtcp/rtp_packet_to_send.h"
#include "xrtc/rtc/modules/pacing/task_queue_paced_sender.h"
#include "xrtc/rtc/pc/network_controller.h"

namespace xrtc
{

    class RtpTransportControllerSend : public TransportFeedbackObserver // rtp控制发送的类
    {
    public:
        RtpTransportControllerSend(webrtc::Clock *clock,
                                   PacingController::PacketSender *packet_sender,
                                   webrtc::TaskQueueFactory *task_queue_factory);
        ~RtpTransportControllerSend();

        void EnqueuePacket(std::unique_ptr<RtpPacketToSend> packet); // 插入队列

        void OnNetworkOk(bool network_ok);

        //实现了TransportFeedbackObserver观察者的纯虚方法
        void OnTransportFeedback(const rtcp::TransportFeedback& feedback) override;
    private:
        void MaybeCreateController();

    private:
        webrtc::Clock *clock_;
        std::unique_ptr<TaskQueuePacedSender> task_queue_pacer_;
        std::unique_ptr<NetworkControllerInterface> controller_; //网络可用的时候就需要创建他
        bool network_ok_ = false;
        rtc::TaskQueue task_queue_; //所有的拥塞控制都在这个task_queue_里面调用
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_PC_RTP_TRANSPORT_CONTROLLER_SEND_H_