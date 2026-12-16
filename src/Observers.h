/**
 * @file Observers.h
 *
 * @brief Manage observers for the observe mechanism of CoAP.
 *
 * It extends ProsecCoAP library with helpers structures to support the Observe mechanism as per RFC 7641.
 */
#pragma once

#include "Definitions.h"

namespace Coap
{
    /**
     * @brief A remote CoAP observer.
     *
     * It tracks a remote observer registered to a specific resource for notifications.
     */
    class Observer
    {
    private:
        /**
         * @brief Indicates whether the observer is currently active.
         */
        bool _active = false;

        /**
         * @brief The 24-bit sequential number for message ordering.
         * @see https://www.rfc-editor.org/rfc/rfc7641.html#section-4.4
         * @see getNextSequentialNumber
         */
        uint32_t _sequentialNumber = 0;

        /**
         * @brief The IP address of the observer.
         */
        IPAddress _ip;
        /**
         * @brief The port of the observer.
         */
        uint16_t _port = 0;
        /**
         * @brief The token used by the observer.
         *
         * The token is used by the remote node to match
         * the notifications to the original request.
         */
        uint8_t _token[COAP_MAX_TOKEN_LENGTH] = {0};
        /**
         * @brief The length of the token.
         *
         * All notifications sent to the observer will use the same token and token length.
         * Note that a value of zero may still be valid.
         */
        uint8_t _tokenLength = 0;
        /**
         * @brief Last seen timestamp in milliseconds.
         */
        unsigned long _lastSeen = 0;

    public:
        /**
         * @brief Default constructor that creates an inactive observer.
         */
        Observer() : _active(false) {}

        /**
         * @brief Constructor that creates an active observer with the given parameters.
         *
         * @param ip The IP address of the observer.
         * @param port The port of the observer.
         * @param token The token used by the observer.
         * @param tokenLength The length of the token in bytes.
         */
        Observer(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength)
            : _ip(ip), _port(port), _tokenLength(tokenLength)
        {
            // Copy the token value, ensuring that we do not exceed the maximum token length.
            memcpy(this->_token, token, tokenLength > COAP_MAX_TOKEN_LENGTH ? COAP_MAX_TOKEN_LENGTH : tokenLength);
            this->activate();
        }

        /**
         * @brief Check if the observer is currently active.
         * @return True if the observer is active, false otherwise.
         *
         * Inactive observers are ignored by the registry and their slot can be reused to store new observers.
         */
        bool isActive() const
        {
            return this->_active;
        }

        /**
         * @brief Check if the observer is stale.
         * @return True if the observer is stale, false otherwise.
         *
         * An observer is considered stale if it is active AND has not been seen for 24 hours or more.
         * @see https://datatracker.ietf.org/doc/html/rfc7641#section-4.5
         */
        bool isStale() const;

        /**
         * @brief Set the observer as active.
         *
         * Setting an observer as active also updates its internal last seen value.
         * Inactive observers are ignored by the registry and their slot can be reused to store new observers.
         */
        void activate();

        /**
         * @brief Mark the observer as seen, updating its last seen timestamp.
         */
        void markAsSeen()
        {
            this->_lastSeen = millis();
        };

        /**
         * @brief Get the last seen timestamp of the observer.
         * @return The last seen timestamp.
         */
        int getLastSeen()
        {
            return this->_lastSeen;
        };

        /**
         * @brief Set the observer as deactivated.
         *
         * Inactive observers are ignored by the registry and their slot can be reused to store new observers.
         */
        void deactivate();

        /**
         * @brief Get the IP address of the observer.
         * @return The IP address.
         */
        IPAddress getIp() const
        {
            return this->_ip;
        }

        /**
         * @brief Get the port of the observer.
         * @return The port number.
         */
        uint16_t getPort() const
        {
            return this->_port;
        }

        /**
         * @brief Get the token pointer used by the observer.
         * @return Pointer to the token.
         */
        const uint8_t *getToken() const
        {
            return this->_token;
        }

        /**
         * @brief Get the token length used by the observer.
         * @return The token length in bytes.
         */
        uint8_t getTokenLength() const
        {
            return this->_tokenLength;
        }

        /**
         * @brief The sequential number for notifications, as per specifications.
         *
         * The sequence number selected for a notification is greater that any preceeding
         * notification to the same observer.
         *
         * As per https://datatracker.ietf.org/doc/html/rfc7641#section-4.4,
         * the sequence number MAY start at any value and MUST NOT increase so fast
         * that it increases by more than 2^23 within less than 256 seconds.
         *
         * @note Only the least significant 24 bits are used.
         */
        uint32_t getNextSequentialNumber();
    };

    /**
     * @brief A resource observer registry.
     *
     * It tracks the observers registered to a specific resource.
     *
     * Example:
     * @code{.cpp}
     * Coap::ObserverRegistry<5> myRegistry; // Create a registry with a maximum of 5 observers.
     * myRegistry.add(ip1, port1, token1, tokenLength1); // Add an observer to the registry.
     * Observer &observer = myRegistry[0]; // Get the first observer in the registry.
     * @endcode
     */
    template <size_t N>
    class ObserverRegistry
    {
        // Ensure N is at least 1.
        static_assert(N >= 1, "ObserverRegistry Error: N must be 1 or greater!");

    private:
        /**
         * @brief Array of observers.
         */
        Observer _observers[N];

    public:
        /**
         * @brief Get the observer at the given index.
         * @param index
         * @return Reference to the observer.
         */
        Observer &operator[](size_t index)
        {
            return _observers[index];
        }

        /**
         * @brief Get the observer at the given index.
         * @param index
         * @return Const reference to the observer.
         */
        const Observer &operator[](size_t index) const
        {
            return _observers[index];
        }

        /**
         * @brief Get the maximum number of observers that can be stored in the registry.
         *
         * @return The maximum number of entries.
         */
        size_t length() const
        {
            return N;
        }

        /**
         * @brief Get the number of active observers currently stored in the registry.
         *
         * @return The number of active observers.
         */
        size_t countActive() const
        {
            size_t count = 0;
            for (size_t i = 0; i < N; i++)
            {
                if (this->_observers[i].isActive())
                    count++;
            }
            return count;
        }

        /**
         * @brief Find the index of an active observer in the registry.
         *
         * @param ip The IP address of the observer.
         * @param port The port of the observer.
         * @param token The token used by the observer.
         * @param tokenLength The length of the token in bytes.
         * @param[out] index The index of the matching observer. Only set if @ref ErrorCode::OK is returned.
         * @return @ref ErrorCode::OK if a matching observer is found,
         *         @ref ErrorCode::NOT_FOUND otherwise.
         *
         * @see operator[] to access the observer at the returned index.
         */
        ErrorCode find(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength, size_t &index) const
        {
            for (size_t i = 0; i < N; i++)
            {
                if (!this->_observers[i].isActive())
                    continue; // Skip inactive observers.
                if (this->_observers[i].getIp() == ip &&
                    this->_observers[i].getPort() == port &&
                    this->_observers[i].getTokenLength() == tokenLength &&
                    memcmp(this->_observers[i].getToken(), token, tokenLength) == 0)
                {
                    index = i;
                    return ErrorCode::OK;
                }
            }
            return ErrorCode::NOT_FOUND;
        }

        /**
         * @brief Check whether an active observer matching the given observer is in the registry.
         *
         * Matches on IP address, port, token and token length.
         *
         * @param observer The observer to look for.
         * @param[out] index The index of the matching observer. Only set if @ref ErrorCode::OK is returned.
         * @return @ref ErrorCode::OK if a matching observer is found,
         *         @ref ErrorCode::NOT_FOUND otherwise.
         *
         * @see find(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength, size_t &index) for the version that takes the individual fields.
         */
        ErrorCode find(const Observer observer, size_t &index) const
        {
            return this->find(observer.getIp(), observer.getPort(), observer.getToken(), observer.getTokenLength(), index);
        }

        /**
         * @brief Add a new active observer to the registry.
         *
         * If an active observer with same data already exists, it will not be added again.
         *
         * @param ip The IP address of the observer.
         * @param port The port of the observer.
         * @param token The token used by the observer.
         * @param tokenLength The length of the token in bytes.
         *
         * @see add(Observer observer) for the version that accepts an Observer object.
         *
         * @note RFC-7641 section 4.1 specifies that the list of observers is keyed by endpoint and token.
         * Each @ref ObserverRegistry instance will be associated to a specific resource/endpoint, so that there is
         * no need to record the endpoint within the registry.
         * Observers are also keyed by IP address and port to differenciate among multiple clients
         * using the same token.
         * Therefore the combination of IP, port and token fully identifies the observer.
         */
        ErrorCode add(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength)
        {
            Observer new_observer(ip, port, token, tokenLength);
            return this->add(new_observer);
        }

        /**
         * @brief Add a new observer to the registry.
         *
         * If the observer already exists and is active, it will not be added again.
         *
         * @param observer The observer to be added. The observer must be active to be added to the registry.
         * @return An error code indicating success or failure. It will return @ref ErrorCode::OK
         *         if the observer is successfully added (or was already present).
         *         It will return @ref ErrorCode::NOT_SUPPORTED if the registry is full
         *         and the observer cannot be added.
         */
        ErrorCode add(const Observer observer)
        {
            if (!observer.isActive())
            {
                // Inactive observer cannot be added to the registry.
                return ErrorCode::INVALID_ARGUMENT;
            }

            // We MUST check if the observer is already present before trying to add it, to avoid duplicates.
            size_t existingIndex;
            ErrorCode findErr = this->find(observer.getIp(), observer.getPort(), observer.getToken(), observer.getTokenLength(), existingIndex);
            if (findErr == ErrorCode::OK)
            {
                // Matching active observer found. No need to add it again.
                return ErrorCode::OK;
            }
            if (findErr != ErrorCode::NOT_FOUND)
            {
                return findErr;
            }

            // New observer.
            // Find the first inactive observer slot and add the new observer there.
            for (size_t i = 0; i < N; i++)
            {
                if (!this->_observers[i].isActive())
                {
                    // Inactive slot found. Add the new observer here.
                    this->_observers[i] = observer;
                    return ErrorCode::OK;
                }
            }
            // Could not find an inactive slot, the registry is full.
            return ErrorCode::NOT_SUPPORTED;
        }

        /**
         * @brief Force add an observer to the registry.
         *
         * It calls @link add(const Observer &observer) @endlink but, if the registry is full,
         * it replaces a pseudo-random entry to make space for the new observer.
         * Note that the RFC 7641 (Observing Resources in CoAP) allows a server to drop
         * observations. Refer to https://datatracker.ietf.org/doc/html/rfc7641#section-3.6.
         *
         * @see add(const Observer &observer) for the non-forced version.
         */
        ErrorCode addForced(const Observer &observer)
        {
            ErrorCode err = add(observer);
            if (err == Coap::ErrorCode::NOT_SUPPORTED)
            {
                // Registry is full, replace a pseudo-random observer.
                size_t randomIndex = millis() % N;
                this->_observers[randomIndex] = observer;
                err = ErrorCode::OK;
            }
            return err;
        }

        /**
         * @brief Force add an observer to the registry using IP, port, and token.
         *
         * @see addForced(const Observer &observer) for the observer-specific version.
         * @see add(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength) for the non-forced version.
         */
        ErrorCode addForced(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength)
        {
            Observer new_observer(ip, port, token, tokenLength);
            return this->addForced(new_observer);
        }

        /**
         * @brief Remove an observer from the registry.
         *
         * The observer must match the provided combination of IP address, port, token and token length.
         *
         * @param ip The IP address of the observer that needs to be removed.
         * @param port The port of the observer.
         * @param token The token used by the observer.
         * @param tokenLength The length of the token in bytes.
         * @return An error code indicating success or failure.
         *         It will return @ref ErrorCode::OK if the observer is successfully removed.
         *         It will return @ref ErrorCode::NOT_FOUND if no matching observer is found
         */
        ErrorCode remove(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength)
        {
            size_t index;
            ErrorCode findErr = this->find(ip, port, token, tokenLength, index);
            if (findErr != ErrorCode::OK)
            {
                return findErr;
            }
            // Matching observer found. Remove it by marking it as inactive.
            this->_observers[index].deactivate();
            return ErrorCode::OK;
        }

        /**
         * @brief Remove any observers with the given combination of IP and port.
         *
         * This method does not consider the token or token length when removing observers.
         * It will remove all observers matching the given IP and port combination.
         *
         * @param ip The IP address of the observer(s) to remove.
         * @param port The port of the observer(s).
         * @return An error code indicating success or failure.
         *         It will return @ref ErrorCode::OK if one or more observers have been removed.
         *         It will return @ref ErrorCode::NOT_FOUND if no matching observer is found
         *
         * @see remove(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength) for the token-specific version.
         */
        ErrorCode remove(IPAddress ip, uint16_t port)
        {
            ErrorCode result = ErrorCode::NOT_FOUND;
            // Find the observer matching the given parameters and remove it.
            for (size_t i = 0; i < N; i++)
            {
                if (!this->_observers[i].isActive())
                    continue; // Skip inactive observers.
                if (this->_observers[i].getIp() == ip &&
                    this->_observers[i].getPort() == port)
                {
                    // Matching observer found. Remove it by marking it as inactive.
                    this->_observers[i].deactivate();
                    result = ErrorCode::OK;
                }
            }
            return result;
        }

        /**
         * @brief Remove any observers with the given IP.
         *
         * This method matches the IP address of the observer(s) and removes all observers with the given IP,
         * regardless of their port or token.
         *
         * @param ip The IP address of the observer(s) to remove.
         * @return An error code indicating success or failure.
         *         It will return @ref ErrorCode::OK if one or more observers have been removed.
         *         It will return @ref ErrorCode::NOT_FOUND if no matching observer is found
         *
         * @see remove(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength) for the token-specific version.
         */
        ErrorCode remove(IPAddress ip)
        {
            ErrorCode result = ErrorCode::NOT_FOUND;
            // Find the observer matching the given parameters and remove it.
            for (size_t i = 0; i < N; i++)
            {
                if (!this->_observers[i].isActive())
                    continue; // Skip inactive observers.
                if (this->_observers[i].getIp() == ip)
                {
                    // Matching observer found. Remove it by marking it as inactive.
                    this->_observers[i].deactivate();
                    result = ErrorCode::OK;
                }
            }
            return result;
        }

        /**
         * @brief Remove an observer from the registry.
         *
         * @param observer The observer to be removed.
         * @return An error code indicating success or failure.
         *
         * @see remove(IPAddress ip, uint16_t port, const uint8_t *token, uint8_t tokenLength) for more details.
         */
        ErrorCode remove(const Observer &observer)
        {
            return this->remove(observer.getIp(), observer.getPort(), observer.getToken(), observer.getTokenLength());
        }

        /**
         * @brief Removes all stale observers from the registry.
         * @return @ref ErrorCode::OK.
         * @see Observer::isStale().
         */
        ErrorCode removeStale()
        {
            for (size_t i = 0; i < N; i++)
            {
                if (this->_observers[i].isActive() && this->_observers[i].isStale())
                {
                    this->_observers[i].deactivate();
                }
            }
            return ErrorCode::OK;
        }
    };
}