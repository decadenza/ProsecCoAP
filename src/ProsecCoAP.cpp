#include "Arduino.h"
#include "ProsecCoAP.h"
#include "Utils.h"

namespace Coap
{

    void Detail::RetransmissionEntry::set(Message message, IPAddress ip, uint16_t port)
    {
        this->message = message;
        this->attempts = 0; // Mark as valid entry.
        this->timeoutBaseInterval = Detail::getRandomTimeout();
        this->nextAttemptDeadline = millis() + this->timeoutBaseInterval;
        this->ip = ip;
        this->port = port;
    }

    ErrorCode Detail::RetransmissionQueue::add(const Message &message, IPAddress ip, uint16_t port)
    {
        // Find an empty slot in the retransmission queue.
        for (size_t i = 0; i < COAP_CONFIRMABLE_MESSAGE_QUEUE_SIZE; i++)
        {
            if (this->_entries[i].isEmpty())
            {
                // Empty slot found. Add the new entry here.
                this->_entries[i].set(message, ip, port);
                return ErrorCode::OK;
            }
        }
        // No empty slot found. Queue is full.
        return ErrorCode::NOT_SUPPORTED;
    }

    ErrorCode Detail::RetransmissionQueue::process(UDP *udp)
    {
        unsigned long now = millis();
        for (size_t i = 0; i < COAP_CONFIRMABLE_MESSAGE_QUEUE_SIZE; i++)
        {
            if (this->_entries[i].isEmpty())
            {
                // This entry is either empty or has exhausted its attempts.
                continue;
            }
            else if (static_cast<long>(now - this->_entries[i].getDeadline()) >= 0) // This handles millis() overflow correctly.
            {
                // Time to retransmit this message.
                // NOTE: We don't handle errors here. If sending fails, we just try again later.
                this->_entries[i].retransmit(udp);
            }
        }
        return ErrorCode::OK;
    }

    void Detail::RetransmissionQueue::matchResponse(const Message &response)
    {
        if (response.getType() != MessageType::ACK &&
            response.getType() != MessageType::RST)
        {
            // Not an acknowledgment or reset message. Ignore.
            return;
        }
        // The ID is used to match the response to the request.
        uint16_t responseId = response.getId();
        for (size_t i = 0; i < COAP_CONFIRMABLE_MESSAGE_QUEUE_SIZE; i++)
        {
            if (this->_entries[i].isEmpty())
            {
                // Empty slot. Ignore.
                continue;
            }
            if (this->_entries[i].message.getId() == responseId)
            {
                // Match found. Set this entry as completed.
                this->_entries[i].setAsCompleted();
                return; // Exit after first match.
            }
        }
    }

    ErrorCode Detail::RetransmissionEntry::retransmit(UDP *udp)
    {
        // Call the low-level send function.
        ErrorCode err = Detail::sendUdp(udp, this->message.asRaw(), this->message.getLength(), this->ip, this->port);
        if (err != ErrorCode::OK)
        {
            return err;
        }
        this->attempts++;
        // Set the next attempt deadline using exponential backoff.
        this->nextAttemptDeadline = millis() + (this->timeoutBaseInterval << this->attempts);
        return ErrorCode::OK;
    }

    ErrorCode Node::serve(const char *path, Callback callback)
    {
        if (path == nullptr || callback == nullptr)
        {
            return ErrorCode::INVALID_ARGUMENT;
        }
        // NOTE: A path == "" is a valid one!
        return this->_serverRegistry.add(path, callback);
    }

    ErrorCode Node::start()
    {
        // begin() returns 1 on success, 0 on failure.
        if (this->_udp->begin(this->_port) == 1)
        {
            return ErrorCode::OK;
        }
        else
        {
            return ErrorCode::NETWORK;
        }
    }

    ErrorCode Node::loop()
    {
        // SECTION Server mode: process incoming packets.
        ErrorCode err;
        {                            // Reducing scope of incomingMessage and uriPath.
            Message incomingMessage; // Will be populated by fromUdp().

            // fromUdp() returns ErrorCode::OK while there are incoming messages.
            while ((err = Message::fromUdp(this->_udp, incomingMessage)) == ErrorCode::OK)
            {
                // SECTION General message validation.
                // Ignore messages that do not match the version.
                // https://datatracker.ietf.org/doc/html/rfc7252#section-3
                if (incomingMessage.getVersion() != COAP_VERSION)
                {
                    continue; // Ignore the message.
                }

                // A token must be between 0-8 bytes.
                // Values 9-15 are not permitted.
                // See https://datatracker.ietf.org/doc/html/rfc7252#section-3
                if (incomingMessage.getTokenLength() > COAP_MAX_TOKEN_LENGTH)
                {
                    continue; // Ignore the message.
                }

                // !SECTION

                MessageCode code = incomingMessage.getCode();
                MessageType type = incomingMessage.getType();

                if (code == MessageCode::EMPTY && type == MessageType::CON)
                {
                    // ANCHOR: Handle empty confirmable messages (CoAP pings).
                    // Reply with a reset message as per https://datatracker.ietf.org/doc/html/rfc7252#section-4.2.
                    // The Reset message MUST echo the Message ID of the Confirmable message and MUST be Empty.
                    //
                    // NOTE: The easiest way to test this is to:
                    // 1. Keep a terminal with coap-server-notls -v 9 open.
                    // 2. Execute printf "\x40\x00\x00\x00" | nc -u -w 2 <IP> <PORT>
                    Message msg(MessageType::RST, MessageCode::EMPTY, incomingMessage.getId());
                    this->send(msg, (this->_udp)->remoteIP(), (this->_udp)->remotePort());
                    continue; // Move to the next incoming message.
                }

                // SECTION Routing request, response and empty messages.
                // https://datatracker.ietf.org/doc/html/rfc7252#section-4.3 Table 1
                if (isRequest(code) && (type == MessageType::CON || type == MessageType::NON))
                {
                    // ANCHOR Handle a request message.
                    // https://datatracker.ietf.org/doc/html/rfc7252#section-4.3 Table 1
                    // https://datatracker.ietf.org/doc/html/rfc7252#section-5.1

                    // Match the message URI to the registered handlers.
                    Callback handler;
                    err = this->_serverRegistry.find(incomingMessage, handler);
                    if (err != ErrorCode::OK)
                    {
                        // No handler found for this path.
                        continue; // Ignore the message.
                    }
                    // Handler found. Call it.
                    handler(incomingMessage, (this->_udp)->remoteIP(), (this->_udp)->remotePort());
                }
                else if (
                    isResponse(code) && (type == MessageType::CON || type == MessageType::NON || type == MessageType::ACK) ||
                    code == MessageCode::EMPTY && (type == MessageType::ACK || type == MessageType::RST))
                {
                    // ANCHOR This is a response (or empty) message. Send to the handler.

                    // Match the response to an outstanding request in the retransmission queue, if present.
                    // This will match ACK or RST messages to their corresponding CON requests.
                    this->_retransmissionQueue.matchResponse(incomingMessage);

                    if (this->_responseHandler != nullptr)
                    {
                        // A response handler was set. Call it.
                        this->_responseHandler(incomingMessage,
                                               (this->_udp)->remoteIP(),
                                               (this->_udp)->remotePort());
                    }
                }
                else
                {
                    // Unexpected message. Ignore.
                    continue;
                }
            }
        }

        // !SECTION End of server mode.

        // SECTION Client mode: process retransmission of outgoing messages.
        this->_retransmissionQueue.process(this->_udp);
        // !SECTION End of client mode.

        return ErrorCode::OK;
    }

    ErrorCode Node::send(const Message &message, IPAddress ip, uint16_t port)
    {
        if (message.getType() == MessageType::CON)
        {
            ErrorCode err = this->_retransmissionQueue.add(message, ip, port);
            if (err != ErrorCode::OK)
            {
                // Failed to add to retransmission queue.
                // Possibly full.
                // A solution is to throttle requests or increase COAP_CONFIRMABLE_MESSAGE_QUEUE_SIZE.
                return err;
            }
        }
        return Detail::sendUdp(this->_udp, message.asRaw(), message.getLength(), ip, port);
    }
}