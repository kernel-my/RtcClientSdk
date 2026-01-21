#ifndef XRTCSDK_XRTC_PC_NETWORK_CONTROLLER_H_
#define XRTCSDK_XRTC_PC_NETWORK_CONTROLLER_H_
#include <api/transport/network_types.h>
namespace xrtc
{

	class NetworkControllerInterface // 接口类
	{
	public:
		virtual ~NetworkControllerInterface() {}

		virtual webrtc::NetworkControlUpdate OnTransportPacketsFeedback(
			const webrtc::TransportPacketsFeedback &) = 0;
	};

} // namespace xrtc

#endif // !XRTCSDK_XRTC_PC_NETWORK_CONTROLLER_H_
