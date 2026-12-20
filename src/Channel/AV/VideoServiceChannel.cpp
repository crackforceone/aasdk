/*
*  This file is part of aasdk library project.
*  Copyright (C) 2018 f1x.studio (Michal Szwaj)
*
*  aasdk is free software: you can redistribute it and/or modify
*  it under the terms of the GNU General Public License as published by
*  the Free Software Foundation; either version 3 of the License, or
*  (at your option) any later version.

*  aasdk is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*  GNU General Public License for more details.
*
*  You should have received a copy of the GNU General Public License
*  along with aasdk. If not, see <http://www.gnu.org/licenses/>.
*/

#include <aasdk_proto/ControlMessageIdsEnum.pb.h>
#include <aasdk_proto/AVChannelMessageIdsEnum.pb.h>
#include <aasdk/Messenger/Timestamp.hpp>
#include <aasdk/Channel/AV/IVideoServiceChannelEventHandler.hpp>
#include <aasdk/Channel/AV/VideoServiceChannel.hpp>
#include <aasdk/Common/Log.hpp>


namespace aasdk
{
namespace channel
{
namespace av
{

VideoServiceChannel::VideoServiceChannel(boost::asio::io_service::strand& strand, messenger::IMessenger::Pointer messenger)
    : ServiceChannel(strand, std::move(messenger), messenger::ChannelId::VIDEO)
{

}

void VideoServiceChannel::receive(IVideoServiceChannelEventHandler::Pointer eventHandler)
{
    auto receivePromise = messenger::ReceivePromise::defer(strand_);
    receivePromise->then(std::bind(&VideoServiceChannel::messageHandler, this->shared_from_this(), std::placeholders::_1, eventHandler),
                        std::bind(&IVideoServiceChannelEventHandler::onChannelError, eventHandler, std::placeholders::_1));

    messenger_->enqueueReceive(channelId_, std::move(receivePromise));
}

messenger::ChannelId VideoServiceChannel::getId() const
{
    return channelId_;
}

void VideoServiceChannel::sendChannelOpenResponse(const proto::messages::ChannelOpenResponse& response, SendPromise::Pointer promise)
{
    auto message(std::make_shared<messenger::Message>(channelId_, messenger::EncryptionType::ENCRYPTED, messenger::MessageType::CONTROL));
    message->insertPayload(messenger::MessageId(proto::ids::ControlMessage::CHANNEL_OPEN_RESPONSE).getData());
    message->insertPayload(response);

    this->send(std::move(message), std::move(promise));
}

void VideoServiceChannel::sendAVChannelSetupResponse(const proto::messages::AVChannelSetupResponse& response, SendPromise::Pointer promise)
{
    auto message(std::make_shared<messenger::Message>(channelId_, messenger::EncryptionType::ENCRYPTED, messenger::MessageType::SPECIFIC));
    message->insertPayload(messenger::MessageId(proto::ids::AVChannelMessage::SETUP_RESPONSE).getData());
    message->insertPayload(response);

    this->send(std::move(message), std::move(promise));
}

void VideoServiceChannel::sendVideoFocusIndication(const proto::messages::VideoFocusIndication& indication, SendPromise::Pointer promise)
{
    auto message(std::make_shared<messenger::Message>(channelId_, messenger::EncryptionType::ENCRYPTED, messenger::MessageType::SPECIFIC));
    message->insertPayload(messenger::MessageId(proto::ids::AVChannelMessage::VIDEO_FOCUS_INDICATION).getData());
    message->insertPayload(indication);

    this->send(std::move(message), std::move(promise));
}

void VideoServiceChannel::sendUpdateUiConfigRequest(const proto::messages::UpdateUiConfigRequest& request, SendPromise::Pointer promise)
{
    AASDK_LOG(info) << "[VideoServiceChannel] UpdateUiConfigRequest (0x8009): " << request.ShortDebugString();
    auto message(std::make_shared<messenger::Message>(channelId_, messenger::EncryptionType::ENCRYPTED, messenger::MessageType::SPECIFIC));
    message->insertPayload(messenger::MessageId(proto::ids::AVChannelMessage::UPDATE_UI_CONFIG_REQUEST).getData());
    message->insertPayload(request);

    this->send(std::move(message), std::move(promise));
}

void VideoServiceChannel::sendAVMediaAckIndication(const proto::messages::AVMediaAckIndication& indication, SendPromise::Pointer promise)
{
    auto message(std::make_shared<messenger::Message>(channelId_, messenger::EncryptionType::ENCRYPTED, messenger::MessageType::SPECIFIC));
    message->insertPayload(messenger::MessageId(proto::ids::AVChannelMessage::AV_MEDIA_ACK_INDICATION).getData());
    message->insertPayload(indication);

    this->send(std::move(message), std::move(promise));
}

void VideoServiceChannel::messageHandler(messenger::Message::Pointer message, IVideoServiceChannelEventHandler::Pointer eventHandler)
{
    messenger::MessageId messageId(message->getPayload());
    common::DataConstBuffer payload(message->getPayload(), messageId.getSizeOf());

    switch(messageId.getId())
    {
    case proto::ids::AVChannelMessage::SETUP_REQUEST:
        this->handleAVChannelSetupRequest(payload, std::move(eventHandler));
        break;
    case proto::ids::AVChannelMessage::START_INDICATION:
        this->handleStartIndication(payload, std::move(eventHandler));
        break;
    case proto::ids::AVChannelMessage::STOP_INDICATION:
        this->handleStopIndication(payload, std::move(eventHandler));
        break;
    case proto::ids::AVChannelMessage::AV_MEDIA_WITH_TIMESTAMP_INDICATION:
        this->handleAVMediaWithTimestampIndication(payload, std::move(eventHandler));
        break;
    case proto::ids::AVChannelMessage::AV_MEDIA_INDICATION:
        eventHandler->onAVMediaIndication(payload);
        break;
    case proto::ids::ControlMessage::CHANNEL_OPEN_REQUEST:
        this->handleChannelOpenRequest(payload, std::move(eventHandler));
        break;
    case proto::ids::AVChannelMessage::VIDEO_FOCUS_REQUEST:
        this->handleVideoFocusRequest(payload, std::move(eventHandler));
        break;
    case proto::ids::AVChannelMessage::UPDATE_UI_CONFIG_FROM_PHONE:
    {
        // Experimental: only logged, to see whether and how the phone answers 0x8009.
        proto::messages::UpdateUiConfigRequest request;
        if(request.ParseFromArray(payload.cdata, payload.size))
        {
            AASDK_LOG(info) << "[VideoServiceChannel] UpdateUiConfig from phone (0x800A): " << request.ShortDebugString();
            eventHandler->onUpdateUiConfig(request);
        }
        else
        {
            AASDK_LOG(info) << "[VideoServiceChannel] UpdateUiConfig from phone (0x800A), " << payload.size << " bytes, not parsable";
        }
        this->receive(std::move(eventHandler));
        break;
    }
    case proto::ids::AVChannelMessage::OVERLAY_PARAMETERS:
    {
        // Integrated overlay: areas where the HU may draw its own content. Logged, for the experiment.
        proto::messages::IntegratedOverlayParametersNotification notification;
        if(notification.ParseFromArray(payload.cdata, payload.size))
        {
            AASDK_LOG(info) << "[VideoServiceChannel] Overlay parameters (0x800D): " << notification.ShortDebugString();
            eventHandler->onIntegratedOverlayParameters(notification);
        }
        else
        {
            AASDK_LOG(info) << "[VideoServiceChannel] Overlay parameters (0x800D), not parsable: " << common::dump(payload);
        }
        this->receive(std::move(eventHandler));
        break;
    }
    case proto::ids::AVChannelMessage::ACTION_TAKEN:
    case proto::ids::AVChannelMessage::UI_CONFIG_REQUEST:
    case proto::ids::AVChannelMessage::MEDIA_STATS:
    case proto::ids::AVChannelMessage::MEDIA_OPTIONS:
    case proto::ids::AVChannelMessage::CRITICAL_UI_NOTIFICATION:
        // Known from open-android-auto, not handled yet: logged with name and raw payload.
        AASDK_LOG(info) << "[VideoServiceChannel] " << proto::ids::AVChannelMessage::Enum_Name(
                               static_cast<proto::ids::AVChannelMessage::Enum>(messageId.getId()))
                        << " (0x" << std::hex << messageId.getId() << std::dec << "), " << payload.size
                        << " bytes: " << common::dump(payload);
        this->receive(std::move(eventHandler));
        break;
    default:
        AASDK_LOG(error) << "[VideoServiceChannel] message not handled: 0x" << std::hex << messageId.getId() << std::dec
                         << " (" << payload.size << " bytes)";
        this->receive(std::move(eventHandler));
        break;
    }
}

void VideoServiceChannel::handleAVChannelSetupRequest(const common::DataConstBuffer& payload, IVideoServiceChannelEventHandler::Pointer eventHandler)
{
    proto::messages::AVChannelSetupRequest request;
    if(request.ParseFromArray(payload.cdata, payload.size))
    {
        eventHandler->onAVChannelSetupRequest(request);
    }
    else
    {
        eventHandler->onChannelError(error::Error(error::ErrorCode::PARSE_PAYLOAD));
    }
}

void VideoServiceChannel::handleStartIndication(const common::DataConstBuffer& payload, IVideoServiceChannelEventHandler::Pointer eventHandler)
{
    proto::messages::AVChannelStartIndication indication;
    if(indication.ParseFromArray(payload.cdata, payload.size))
    {
        eventHandler->onAVChannelStartIndication(indication);
    }
    else
    {
        eventHandler->onChannelError(error::Error(error::ErrorCode::PARSE_PAYLOAD));
    }
}

void VideoServiceChannel::handleStopIndication(const common::DataConstBuffer& payload, IVideoServiceChannelEventHandler::Pointer eventHandler)
{
    proto::messages::AVChannelStopIndication indication;
    if(indication.ParseFromArray(payload.cdata, payload.size))
    {
        eventHandler->onAVChannelStopIndication(indication);
    }
    else
    {
        eventHandler->onChannelError(error::Error(error::ErrorCode::PARSE_PAYLOAD));
    }
}

void VideoServiceChannel::handleChannelOpenRequest(const common::DataConstBuffer& payload, IVideoServiceChannelEventHandler::Pointer eventHandler)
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
}

void VideoServiceChannel::handleVideoFocusRequest(const common::DataConstBuffer& payload, IVideoServiceChannelEventHandler::Pointer eventHandler)
{
    proto::messages::VideoFocusRequest request;
    if(request.ParseFromArray(payload.cdata, payload.size))
    {
        eventHandler->onVideoFocusRequest(request);
    }
    else
    {
        eventHandler->onChannelError(error::Error(error::ErrorCode::PARSE_PAYLOAD));
    }
}

void VideoServiceChannel::handleAVMediaWithTimestampIndication(const common::DataConstBuffer& payload, IVideoServiceChannelEventHandler::Pointer eventHandler)
{
    if(payload.size >= sizeof(messenger::Timestamp::ValueType))
    {
        messenger::Timestamp timestamp(payload);
        eventHandler->onAVMediaWithTimestampIndication(timestamp.getValue(), common::DataConstBuffer(payload.cdata, payload.size, sizeof(messenger::Timestamp::ValueType)));
    }
    else
    {
        eventHandler->onChannelError(error::Error(error::ErrorCode::PARSE_PAYLOAD));
    }
}

}
}
}
