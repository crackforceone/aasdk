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

#include <aasdk_proto/ControlMessageIdsEnum.pb.h>
#include <aasdk_proto/PhoneStatusChannelMessageIdsEnum.pb.h>
#include <aasdk/Channel/PhoneStatus/PhoneStatusServiceChannel.hpp>
#include <aasdk/Common/Log.hpp>

namespace aasdk
{
namespace channel
{
namespace phonestatus
{

PhoneStatusServiceChannel::PhoneStatusServiceChannel(boost::asio::io_service::strand& strand, messenger::IMessenger::Pointer messenger)
    : ServiceChannel(strand, std::move(messenger), messenger::ChannelId::PHONE_STATUS)
{
}

void PhoneStatusServiceChannel::receive(IPhoneStatusServiceChannelEventHandler::Pointer eventHandler)
{
    auto receivePromise = messenger::ReceivePromise::defer(strand_);
    receivePromise->then(std::bind(&PhoneStatusServiceChannel::messageHandler, this->shared_from_this(), std::placeholders::_1, eventHandler),
                        std::bind(&IPhoneStatusServiceChannelEventHandler::onChannelError, eventHandler, std::placeholders::_1));

    messenger_->enqueueReceive(channelId_, std::move(receivePromise));
}

messenger::ChannelId PhoneStatusServiceChannel::getId() const
{
    return channelId_;
}

void PhoneStatusServiceChannel::sendChannelOpenResponse(const proto::messages::ChannelOpenResponse& response, SendPromise::Pointer promise)
{
    auto message(std::make_shared<messenger::Message>(channelId_, messenger::EncryptionType::ENCRYPTED, messenger::MessageType::CONTROL));
    message->insertPayload(messenger::MessageId(proto::ids::ControlMessage::CHANNEL_OPEN_RESPONSE).getData());
    message->insertPayload(response);

    this->send(std::move(message), std::move(promise));
}

void PhoneStatusServiceChannel::messageHandler(messenger::Message::Pointer message, IPhoneStatusServiceChannelEventHandler::Pointer eventHandler)
{
    messenger::MessageId messageId(message->getPayload());
    common::DataConstBuffer payload(message->getPayload(), messageId.getSizeOf());

    switch(messageId.getId())
    {
    case proto::ids::ControlMessage::CHANNEL_OPEN_REQUEST:
    {
        proto::messages::ChannelOpenRequest request;
        if(request.ParseFromArray(payload.cdata, payload.size))
        {
            eventHandler->onChannelOpenRequest(request);
        }
        else
        {
            eventHandler->onChannelError(error::Error(error::ErrorCode::PARSE_PAYLOAD));
        }
        break;
    }
    case proto::ids::PhoneStatusChannelMessage::STATUS_UPDATE:
    {
        proto::messages::PhoneStatusUpdate update;
        if(update.ParseFromArray(payload.cdata, payload.size))
        {
            eventHandler->onPhoneStatusUpdate(update);
        }
        else
        {
            AASDK_LOG(error) << "[PhoneStatusServiceChannel] could not parse status update: " << common::dump(payload);
        }
        this->receive(std::move(eventHandler));
        break;
    }
    default:
        AASDK_LOG(error) << "[PhoneStatusServiceChannel] message not handled: 0x" << std::hex << messageId.getId() << std::dec
                         << " : " << common::dump(payload);
        this->receive(std::move(eventHandler));
        break;
    }
}

}
}
}
