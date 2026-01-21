#include "xrtc/rtc/modules/congestion_controller/google_cc/google_cc_network_controller.h"

namespace xrtc
{

    GoogleCcNetworkController::GoogleCcNetworkController()
    {
    }

    GoogleCcNetworkController::~GoogleCcNetworkController()
    {
    }

    webrtc::NetworkControlUpdate GoogleCcNetworkController::OnTransportPacketsFeedback(const webrtc::TransportPacketsFeedback &report)
    {
        return webrtc::NetworkControlUpdate();
    }
}