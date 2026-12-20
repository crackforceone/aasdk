/*
*  This file is part of aasdk library project.
*
*  aasdk is free software: you can redistribute it and/or modify
*  it under the terms of the GNU General Public License as published by
*  the Free Software Foundation; either version 3 of the License, or
*  (at your option) any later version.
*
*  Phone status channel (service type 13). Message layout from open-android-auto.
*/

#pragma once

#include <aasdk/Channel/ServiceChannel.hpp>
#include <aasdk/Channel/PhoneStatus/IPhoneStatusServiceChannel.hpp>

namespace aasdk
{
namespace channel
{
namespace phonestatus
{

class PhoneStatusServiceChannel: public IPhoneStatusServiceChannel, public ServiceChannel, public std::enable_shared_from_this<PhoneStatusServiceChannel>
{
public:
    PhoneStatusServiceChannel(boost::asio::io_service::strand& strand, messenger::IMessenger::Pointer messenger);

    void receive(IPhoneStatusServiceChannelEventHandler::Pointer eventHandler) override;
    void sendChannelOpenResponse(const proto::messages::ChannelOpenResponse& response, SendPromise::Pointer promise) override;
    messenger::ChannelId getId() const override;

private:
    using std::enable_shared_from_this<PhoneStatusServiceChannel>::shared_from_this;
    void messageHandler(messenger::Message::Pointer message, IPhoneStatusServiceChannelEventHandler::Pointer eventHandler);
};

}
}
}
