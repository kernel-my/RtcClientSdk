#ifndef XRTCSDK_XRTC_RTC_MODULES_CONGESTION_CONTROLLER_GOOC_CC_GOOG_CC_NETWORK_CONTROLLER_H_
#define XRTCSDK_XRTC_RTC_MODULES_CONGESTION_CONTROLLER_GOOC_CC_GOOG_CC_NETWORK_CONTROLLER_H_
#include "xrtc/rtc/pc/network_controller.h"
namespace xrtc
{

	class GoogleCcNetworkController : public NetworkControllerInterface // 拥塞控制的入口类
	{
	public:
		GoogleCcNetworkController();
		~GoogleCcNetworkController() override;

		webrtc::NetworkControlUpdate OnTransportPacketsFeedback(
			const webrtc::TransportPacketsFeedback &report);
	};

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_CONGESTION_CONTROLLER_GOOC_CC_GOOG_CC_NETWORK_CONTROLLER_H_
