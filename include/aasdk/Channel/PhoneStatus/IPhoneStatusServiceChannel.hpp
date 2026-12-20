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

#include <memory>
#include <aasdk_proto/ChannelOpenResponseMessage.pb.h>
#include <aasdk/Messenger/ChannelId.hpp>
#include <aasdk/Channel/Promise.hpp>
#include <aasdk/Channel/PhoneStatus/IPhoneStatusServiceChannelEventHandler.hpp>

namespace aasdk
{
namespace channel
{
namespace phonestatus
{

class IPhoneStatusServiceChannel
{
public:
    typedef std::shared_ptr<IPhoneStatusServiceChannel> Pointer;

    IPhoneStatusServiceChannel() = default;
    virtual ~IPhoneStatusServiceChannel() = default;

    virtual void receive(IPhoneStatusServiceChannelEventHandler::Pointer eventHandler) = 0;
    virtual void sendChannelOpenResponse(const proto::messages::ChannelOpenResponse& response, SendPromise::Pointer promise) = 0;
    virtual messenger::ChannelId getId() const = 0;
};

}
}
}
