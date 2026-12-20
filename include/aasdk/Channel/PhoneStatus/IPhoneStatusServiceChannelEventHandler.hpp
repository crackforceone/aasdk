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
#include <aasdk_proto/ChannelOpenRequestMessage.pb.h>
#include <aasdk_proto/PhoneStatusMessage.pb.h>
#include <aasdk/Error/Error.hpp>

namespace aasdk
{
namespace channel
{
namespace phonestatus
{

class IPhoneStatusServiceChannelEventHandler
{
public:
    typedef std::shared_ptr<IPhoneStatusServiceChannelEventHandler> Pointer;

    IPhoneStatusServiceChannelEventHandler() = default;
    virtual ~IPhoneStatusServiceChannelEventHandler() = default;

    // Call receive() again after handling it, as for the other channels.
    virtual void onChannelOpenRequest(const proto::messages::ChannelOpenRequest& request) = 0;
    // Calls and signal strength. The channel re-arms receive itself: do not call receive() here.
    virtual void onPhoneStatusUpdate(const proto::messages::PhoneStatusUpdate& update) = 0;
    virtual void onChannelError(const error::Error& e) = 0;
};

}
}
}
