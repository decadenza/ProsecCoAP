/**
 * @file ProsecCoAP.h
 * @brief Main header file for the ProsecCoAP library.
 * @author Pasquale Lafiosca
 * @copyright This software is released under the MIT License. Refer to LICENSE.txt for licensing information.
 *
 * ProsecCoAP is the Arduino implementation of the CoAP protocol.
 * Refer to README.md for details.
 */
#pragma once

// Common types and definitions.
#include "Definitions.h"

// Public utility helpers.
#include "Utils.h"

// internal implementation details.
#include "detail/Detail.h"

// Observers management functionality.
#include "Observer.h"

// Message and related handling functionality.
#include "Message.h"

/**
 * @namespace Coap
 * @brief Main namespace.
 *
 * All library enums, classes and functions are defined within this namespace.
 */
namespace Coap
{

    class Node; // Forward declaration.

    namespace Detail
    {
        /**
         * @brief An entry in the retransmission queue.
         *
         * @ref RetransmissionQueue uses this structure to store entries.
         *
         * This needs to be declared after @ref Message is fully declared.
         */
        struct RetransmissionEntry
        {
            /** @brief The CoAP message to be retransmitted. */
            Coap::Message message;
            /** @brief Count of retransmission attempts done.
             *
             * If attempts reach COAP_MAX_RETRANSMIT, the item is considered expired.
             */
            unsigned short attempts = COAP_MAX_RETRANSMIT;
            /** @brief The base timeout interval (randomly assigned between COAP_ACK_MIN_TIMEOUT_MS and COAP_ACK_MAX_TIMEOUT_MS).
             *
             * This will be doubled on each retransmission attempt.
             */
            unsigned long timeoutBaseInterval = COAP_ACK_MAX_TIMEOUT_MS;
            /** @brief Timestamp for the next attempt. */
            unsigned long nextAttemptDeadline = 0;
            /** @brief Destination IP address. */
            IPAddress ip;
            /** @brief Destination port. */
            uint16_t port = 0;

            /**
             * @brief Default constructor.
             *
             * By default the entry is expired.
             */
            RetransmissionEntry() = default;

            /**
             * @brief Set a retransmission entry.
             *
             * This copies the message by value into the entry, so it is available for retransmission.
             * Attempts are initialised as 0 to mark the entry as valid.
             * Timeout interval is initialised with a random value as per protocol specifications.
             * The next attempt deadline is initialised accordingly.
             *
             * @param message The CoAP message to be retransmitted, copied into the entry.
             * @param ip The destination IP address.
             * @param port The destination UDP port.
             */
            void set(Coap::Message message, IPAddress ip, uint16_t port);

            /**
             * @brief Check if the entry can be considered empty.
             *
             * An entry is considered empty when the number of attempts
             * reaches @ref COAP_MAX_RETRANSMIT.
             *
             * @return true if the entry has expired, false otherwise.
             */
            bool isEmpty() const
            {
                return this->attempts >= COAP_MAX_RETRANSMIT;
            }

            /**
             * @brief Retrieve the entry deadline.
             *
             * @return The timestamp (in milliseconds) of the next attempt deadline.
             */
            unsigned long getDeadline() const
            {
                return this->nextAttemptDeadline;
            }

            /**
             * @brief Mark the entry as completed.
             *
             * This sets the number of attempts to @ref COAP_MAX_RETRANSMIT.
             */
            void setAsCompleted()
            {
                this->attempts = COAP_MAX_RETRANSMIT;
            }

            /**
             * @brief Retransmit the message using the given Node instance.
             *
             * This sends the message and increments the attempts counter.
             * It also schedules the next timeout interval as per protocol specifications.
             *
             * @param udp The UDP instance used for retransmission.
             * @return An error code indicating success or failure.
             */
            ErrorCode retransmit(UDP *udp);
        };

        /**
         * @brief Class to track outgoing confirmable messages.
         *
         * This is used by @ref Node::loop to implement retransmission as per specifications.
         */
        class RetransmissionQueue
        {
        private:
            /**
             * @brief Array of retransmission entries.
             */
            RetransmissionEntry _entries[COAP_CONFIRMABLE_MESSAGE_QUEUE_SIZE];

        public:
            RetransmissionQueue() = default;

            /**
             * @brief Add a new entry to the retransmission queue.
             *
             * @param message The CoAP message to be retransmitted.
             * @param ip The destination IP address.
             * @param port The destination UDP port.
             * @return An error code indicating success or failure.
             *         It returns @ref ErrorCode::OK on success.
             *         It returns @ref ErrorCode::NOT_SUPPORTED if the queue is full.
             *         Increase @ref COAP_CONFIRMABLE_MESSAGE_QUEUE_SIZE to allow more entries.
             */
            ErrorCode add(const Coap::Message &message, IPAddress ip, uint16_t port);

            /**
             * @brief Process the retransmission queue.
             *
             * @param udp The UDP instance used for retransmission.
             *
             * @return An error code indicating success or failure. It will return
             *        @ref ErrorCode::OK on success (even if no retransmissions were necessary).
             */
            ErrorCode process(UDP *udp);

            /**
             * @brief Match a response with the original request and removes it from the retransmission queue.
             *
             * If the response is not of type @ref MessageType::ACK or @ref MessageType::RST,
             * this function exits immediately.
             * Responses are matched with the original request based on the message ID.
             * If a matching entry is found, it is marked as completed and removed from the queue.
             *
             * @see https://datatracker.ietf.org/doc/html/rfc7252#section-4.2
             *
             * @note The retransmission matching is based on the message ID, and prevents duplication.
             * It is different from *logic* request/response matching, which is based on the token.
             *
             * @param response The received CoAP response message.
             */
            void matchResponse(const Coap::Message &response);
        };
    }

    /**
     * @brief The CoAP node that runs on a device.
     *
     * It uses an underlying UDP instance for communication.
     * It provides methods to send and receive CoAP messages.
     *
     * @see Message
     */
    class Node
    {
    private:
        /** @brief The internal UDP instance used for communication. */
        UDP *_udp;
        /** @brief The local UDP port used for communication. */
        uint16_t _port;
        /** @brief The callback fuction for handling incoming response messages. */
        Callback _responseHandler;
        /** @brief The registry of URI paths and their associated callbacks. */
        Detail::UriRegistry _serverRegistry;
        /** @brief Retransmission queue for confirmable messages. */
        Detail::RetransmissionQueue _retransmissionQueue;

    public:
        /**
         * @brief Build a CoAP node using the given UDP instance.
         *
         * This instance will use the default CoAP port (@ref COAP_DEFAULT_PORT).
         *
         * @param udp The UDP instance to use for communication.
         */
        Node(UDP &udp) : Node(udp, COAP_DEFAULT_PORT) {}

        /**
         * @brief Build a CoAP node using the given UDP instance and port.
         *
         * @param udp The UDP instance to use for communication.
         * @param port The local UDP port to use for communication.
         */
        Node(UDP &udp, uint16_t port) : _udp(&udp), _port(port), _responseHandler(nullptr), _retransmissionQueue() {}

        /**
         * @brief Get the local port used by this CoAP node.
         * @return The local UDP port number.
         */
        uint16_t getPort() const
        {
            return this->_port;
        }

        /**
         * @brief Start the CoAP instance.
         *
         * It starts the underlying UDP instance, enabling communication.
         * The UDP instance is bound to the local port specified at construction time.
         *
         * @returns ErrorCode::OK on success, or an error code on failure.
         */
        ErrorCode start();

        /**
         * @brief Set the response callback.
         *
         * The response handler is invoked when a message of type @ref MessageType::ACK or @ref MessageType::RST
         * is received, allowing the application to handle the response.
         * The callback is unique for all the responses sent to this Coap instance.
         *
         * Note that transmission ACK are also received internally by the retrasmission queue,
         * so that retransmission can be stopped.
         *
         * Responses to different requests must be differentiated by matching the message ID.
         *
         * @param handler The callback function to handle acknowledgements.
         */
        void setResponseHandler(Callback handler) { _responseHandler = handler; }

        /**
         * @brief Serve a given URI path with the specified callback.
         *
         * The callback is invoked when a request message targeting the given path is received.
         *
         * @param path The URI path to serve with **no leading slash**
         *             and no other special characters. A trailing slash is
         *             ignored when matching the path.
         *             If the path already exists, the callback is updated.
         *             Paths are *case-sensitive.
         *             Examples of valid paths are:
         *                 - `test`
         *                 - `sensors/temp`
         * @param callback The callback function to handle requests to the given path.
         *
         * @return An error code indicating success or failure.
         *
         * @warning A path that does not respect the format won't work.
         * @warning The path string pointer must remain valid for the entire lifetime
         *          of the registry. It is recommended to use constant strings.
         */
        ErrorCode serve(const char *path, Callback callback);

        /**
         * @brief Perform a single iteration of the CoAP event loop.
         *
         * **This method MUST be called in the main loop() of your application.**
         *
         * It is responsible for processing incoming messages,
         * handling retransmissions, and invoking the response handler for received messages.
         *
         * @return An error code indicating success or failure.
         */
        ErrorCode loop();

        /**
         * @brief Send a CoAP message to the specified IP address and port.
         *
         * If the message is of type @ref COAP_CONFIRMABLE, it is added to the retransmission queue.
         * The retransmission queue behaves as per RFC 7252 and is processed in the @ref loop() method.
         * Its behaviour can be configured via @ref COAP_CONFIRMABLE_MESSAGE_QUEUE_SIZE,
         * @ref COAP_MAX_RETRANSMIT and @ref COAP_ACK_TIMEOUT_MS.
         *
         * @param message The CoAP message to send.
         * @param ip The destination IP address.
         * @param port The destination UDP port. This may be different from the local or the default port.
         * @return An error code indicating success or failure.
         */
        ErrorCode send(const Message &message, IPAddress ip, uint16_t port);

        /**
         * @brief Send a CoAP message to the specified observer.
         *
         * This is a convenience method that extracts the IP address and port from the observer
         * and calls the primary send method.
         *
         * @param message The CoAP message to send.
         * @param observer The observer to send the message to.
         *
         * @return An error code indicating success or failure.
         * @see send(const Message &message, IPAddress ip, uint16_t port)
         */
        ErrorCode send(const Message &message, Observer observer)
        {
            return send(message, observer.getIp(), observer.getPort());
        }
    };

} // End of namespace Coap
