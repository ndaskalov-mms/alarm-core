#pragma once

#include <stdio.h>
#include <string.h>
#include <cstdarg>
#include <stdint.h>
#include "alarm-core.h"

class MqttProcessor; // forward

#define MQTT_RECONNECT_mS 3000

#ifndef ARDUINO
#include <MQTTClient.h>
using   MqttClientHandle = MQTTClient;          // Paho C client handle (void*)
#define MQTT_CLIENT_HANDLE_INIT nullptr
#else
#include <PubSubClient.h>                       // or whichever Arduino MQTT lib you use
using   MqttClientHandle = PubSubClient*;       // pointer to Arduino MQTT client object
#define MQTT_CLIENT_HANDLE_INIT nullptr
#endif

// using RouteHandler = ...; — defines RouteHandler as a new name (alias) for the type that follows
using RouteHandler = bool (*)(MqttProcessor&, const char* payload, size_t length, ALARM_DOMAINS_t domain);

// mqttRoute — describes a single entry in the MQTT topic routing table.
// Each incoming MQTT message's topic is compared against 'topic' (using 'topicLen'
// for a length-bound comparison, avoiding the need for null-terminated strings).
// On a match, 'handler' is invoked to process the payload for the given 'domain'.
struct mqttRoute {
    const char* topic;          // MQTT topic string (or suffix) this route matches against
    size_t          topicLen;   // precomputed length of 'topic', used for fast/length-bound comparisons
    RouteHandler    handler;    // function pointer invoked to process a payload matching this topic
    ALARM_DOMAINS_t domain;     // alarm domain (zones, partitions, global options, etc.) this route targets
    const char* description;    // human-readable description of the route's purpose, for logging/diagnostics
};

//
// MqttProcessor class definition. Provides interface to MQTT client. Receives reference to
// alarmJSON class instance and Alarm class instance (dependany injection). This way,  "injecting" the dependencies
// (m_jsonParser, m_alarm) is implemented. What is received on particular MQTT topic is routed to 
// processIncommingMQTTmsg() method, which then calls appropriate JSON processor (processConfigMessage() or
// processControlMessage() -> processByDomain() or other) based on the topic and payload. Than they
// call to process alarmJSON object functions like processConfigJsonPld(), processControlJsonPld(), etc
//
class MqttProcessor {
public:
    MqttProcessor(alarmJSON& jsonParser, Alarm& alarm) : m_jsonParser(jsonParser), m_alarm(alarm) {
        // dependancy injection of alarmJSON& jsonParser and  Alarm& alarm
        // LOG_CRITICAL("MqttProcessor initialized with parser and alarm instances.\n"); // Arduino cannot prints in constructor
    }

    // Read-only accessors let the shared subscription helper use the same topics
    // as routing without duplicating the route list.
    static size_t routeCount() { return MQTT_ROUTE_COUNT; }
    static const char* routeTopic(size_t i) { return mqttRoutes[i].topic; }

    /**
     * @brief Routes an incoming MQTT message to the matching registered handler.
     *
     * Iterates over the static `mqttRoutes` table and compares the given topic
     * against each registered route's topic using `topicEquals`. When a match
     * is found, the corresponding handler is invoked with this instance, the
     * payload, its length, and the route's associated domain.
     *
     * @param topic     Pointer to the MQTT topic string (not null-terminated guaranteed).
     * @param topicLen  Length of the topic string in bytes.
     * @param payload   Pointer to the raw MQTT payload buffer.
     * @param length    Length of the payload buffer in bytes.
     * @return true if a matching route was found and its handler returned true;
     *         false if no matching route was found, the handler failed, or
     *         `topic`/`payload` is null.
     */
    bool processIncomingMQTTmsg(const char* topic, size_t topicLen, const char* payload, size_t length) {
        if (!topic || !payload) return false;

        for (size_t i = 0; i < MQTT_ROUTE_COUNT; ++i) {
            if (topicEquals(topic, topicLen, mqttRoutes[i].topic, mqttRoutes[i].topicLen)) {
                return mqttRoutes[i].handler(*this, payload, length, mqttRoutes[i].domain);
            }
        }

        LOG_CRITICAL("No handler found for topic (len=%zu)\n", topicLen);
        return false;
    }

    // Backward-compatible overload for null-terminated callers
    bool processIncomingMQTTmsg(const char* topic, const char* payload, size_t length) {
        if (!topic) return false;
        return processIncomingMQTTmsg(topic, strlen(topic), payload, length);
    }

    void publish2broker(const char* payload, const char* topic, ...);

private:
    /**
     * @brief Dispatches a domain-specific control/config JSON payload to the JSON parser.
     *
     * Used as a handler for topics that target a specific alarm domain (e.g., zones,
     * partitions, outputs) rather than the full system configuration.
     *
     * @param self    Reference to the MqttProcessor instance invoking this handler.
     * @param payload Pointer to the raw JSON payload bytes received on the MQTT topic.
     * @param length  Length of the payload buffer, in bytes.
     * @param domain  The alarm domain the payload applies to.
     * @return true if the payload was parsed and applied successfully; false otherwise.
     */
    static bool handleDomainConfig(MqttProcessor& self, const char* payload, size_t length, ALARM_DOMAINS_t domain) {
        return self.m_jsonParser.processControlJsonPld(payload, length, domain);
    }

    /**
     * @brief Dispatches a full system configuration JSON payload to the JSON parser.
     *
     * Used as a handler for topics that provide the entire alarm configuration at once,
     * as opposed to a single domain's control data. The domain parameter is unused because
     * the full configuration payload is not scoped to a single domain.
     *
     * @param self    Reference to the MqttProcessor instance invoking this handler.
     * @param payload Pointer to the raw JSON payload bytes received on the MQTT topic.
     * @param length  Length of the payload buffer, in bytes.
     * @param unused  Unused domain parameter, present to match the common handler signature.
     * @return true if the full configuration was parsed and applied successfully (parser
     *         returned 0); false otherwise.
     */
    static bool handleFullConfig(MqttProcessor& self, const char* payload, size_t length, ALARM_DOMAINS_t unused) {
        return (self.m_jsonParser.processConfigJsonPld(payload, length) == 0);
    }

    /**
     * @brief Compares two topic name buffers for exact equality.
     *
     * Performs a length check followed by a byte-wise comparison, avoiding reliance on
     * null-termination so it is safe for non-null-terminated topic buffers.
     *
     * @param a    Pointer to the first topic string's bytes (may be nullptr).
     * @param aLen Length of the first topic string, in bytes.
     * @param b    Pointer to the second topic string's bytes (may be nullptr).
     * @param bLen Length of the second topic string, in bytes.
     * @return true if both pointers are non-null, lengths match, and all bytes are equal;
     *         false otherwise.
     */
    static bool topicEquals(const char* a, size_t aLen, const char* b, size_t bLen) {
        return a && b && (aLen == bLen) && (memcmp(a, b, aLen) == 0);
    }

    // Routes
    /**
     * @brief Static table of registered MQTT topic routes.
     * Declared here (incomplete array) and defined out-of-line with its full
     * initializer list once all route topics/handlers are known. Each entry
     * maps a topic string to the handler responsible for processing payloads
     * received on that topic, along with the alarm domain it targets.
     *
     * @see processIncomingMQTTmsg() for how this table is consulted.
     */
    static const mqttRoute mqttRoutes[];

    /**
     * @brief Number of entries in `mqttRoutes`.
     * Computed automatically from `sizeof(mqttRoutes) / sizeof(mqttRoutes[0])`
     * at the point of definition, so it always stays in sync with the route
     * table without needing to be updated manually when routes are added or
     * removed.
     */
    static const size_t MQTT_ROUTE_COUNT;

	alarmJSON& m_jsonParser;    // reference to the JSON parser instance used for processing incoming MQTT payloads
	Alarm& m_alarm;             // reference to the Alarm instance, allowing this processor to interact with the alarm system as needed
};

//
// Route table definition
//

// table of MQTT routes and their corresponding handlers
const mqttRoute MqttProcessor::mqttRoutes[] = {
    { MQTT_FULL_CONFIG_TOPIC,       sizeof(MQTT_FULL_CONFIG_TOPIC) - 1,         &MqttProcessor::handleFullConfig,   RESERVED,        "Full alarm config" },
    { MQTT_ZONES_CONTROL_TOPIC,     sizeof(MQTT_ZONES_CONTROL_TOPIC) - 1,       &MqttProcessor::handleDomainConfig, ZONES_CMD,       "Control zones" },
    { MQTT_PARTITIONS_CONTROL_TOPIC,sizeof(MQTT_PARTITIONS_CONTROL_TOPIC) - 1,  &MqttProcessor::handleDomainConfig, PARTITIONS_CMD,  "Control partitions" },
    { MQTT_OUTPUTS_CONTROL_TOPIC,   sizeof(MQTT_OUTPUTS_CONTROL_TOPIC) - 1,     &MqttProcessor::handleDomainConfig, PGMS_CMD,        "Control outputs" },
    { MQTT_GLOBAL_OPT_CONTROL_TOPIC,sizeof(MQTT_GLOBAL_OPT_CONTROL_TOPIC) - 1,  &MqttProcessor::handleDomainConfig, GLOBAL_OPT_CFG,  "Global options config patch" },
};
const size_t MqttProcessor::MQTT_ROUTE_COUNT = sizeof(MqttProcessor::mqttRoutes) / sizeof(MqttProcessor::mqttRoutes[0]);

// -------------------- MQTT CLIENT CONTEXT (shared across platforms) --------------------
/**
 * @brief Holds the runtime state and configuration for a single MQTT client connection.
 *
 * This structure is shared across all supported platform backends (e.g. Paho on
 * desktop/Windows, platform-native MQTT clients on Arduino/ESP) so that connection
 * state, credentials, and reconnect bookkeeping are stored in a single, portable
 * location regardless of the underlying MQTT implementation.
 */
struct mqttContext {
    MqttClientHandle client = MQTT_CLIENT_HANDLE_INIT; // Handle to the platform-specific MQTT client instance.
    MqttProcessor* processor = nullptr;                // Pointer to the processor responsible for routing incoming MQTT messages.

    char        brokerAddressBuf[64] = { 0 }; // Persistent storage for the broker host/address string (copied in, not just referenced).
    const char* brokerAddress = nullptr;      // Points at brokerAddressBuf once populated; kept as const char* for compatibility with existing call sites.
    uint16_t    brokerPort = 0;               // Port of the MQTT broker, populated for platforms that connect via separate host/port (e.g. Arduino/PubSubClient).
    const char* clientId = nullptr;           // Client identifier used when connecting to the broker.
    const char* user = nullptr;               // Username used for broker authentication, if required.
    const char* pass = nullptr;               // Password used for broker authentication, if required.

    uint32_t lastReconnectAttemptMs = 0; // Timestamp (ms) of the last reconnect attempt, used to throttle retries.
    bool subscribed = false;             // Tracks whether topic subscriptions have been (re-)established on the current connection.

    const char* lwtTopic = nullptr;
    const char* onlinePayload = "online";
    const char* offlinePayload = "offline";
    int  lwtQos = 1;
    bool lwtRetain = true;
};

using MqttSubscribeTopic = bool (*)(mqttContext&, const char*, int);

static bool mqttSubscribeAll(mqttContext& ctx, MqttSubscribeTopic subscribeTopic) {
    if (!ctx.client || !subscribeTopic) return false;

    bool ok = true;
    const size_t count = MqttProcessor::routeCount();
    LOG_DEBUG("MQTT subscribing to %u topic(s)...\n", (unsigned)count);

    for (size_t i = 0; i < count; ++i) {
        const char* topic = MqttProcessor::routeTopic(i);
        const bool result = subscribeTopic(ctx, topic, 1);
        LOG_DEBUG("  - %s : %s\n", topic, result ? "OK" : "FAILED");
        ok &= result;
    }

    ctx.subscribed = ok;
    if (!ok) {
        LOG_ERROR("MQTT subscribe failed\n");
    }
    else {
        LOG_INFO("MQTT subscribe succeeded for all %u topics\n", (unsigned)count);
    }
    return ok;
}

#ifndef ARDUINO                          // Windows/desktop path (Paho C)
#include <MQTTClient.h>

// -------------------- PAHO WRAPPER FUNCTIONS --------------------
static bool pahoInit(
    mqttContext& ctx,
    MqttProcessor& processor,
    const char* brokerAddress,
    const char* clientId,
    const char* user,
    const char* pass)
{
    ctx.processor = &processor;
    ctx.brokerAddress = brokerAddress;
    ctx.clientId = clientId;
    ctx.user = user;
    ctx.pass = pass;
    ctx.subscribed = false;
    ctx.lastReconnectAttemptMs = 0;

    const int rc = MQTTClient_create(
        &ctx.client,
        ctx.brokerAddress,
        ctx.clientId,
        MQTTCLIENT_PERSISTENCE_NONE,
        nullptr);

    if (rc != MQTTCLIENT_SUCCESS) {
        lprintf("MQTTClient_create failed rc=%d\n", rc);
        return false;
    }
    else  
        lprintf("MQTTClient_create succeeded \n");
    return true;
}

static bool pahoSubscribeTopic(mqttContext& ctx, const char* topic, int qos) {
    return MQTTClient_subscribe(ctx.client, topic, qos) == MQTTCLIENT_SUCCESS;
}

static bool pahoConnectAndSubscribe(mqttContext& ctx) {  // used only in pahoService() to reconnect and subscribe if connection is lost
    if (!ctx.client) return false;
    if (MQTTClient_isConnected(ctx.client))
        return ctx.subscribed || mqttSubscribeAll(ctx, pahoSubscribeTopic);

    MQTTClient_connectOptions connOpts = MQTTClient_connectOptions_initializer;
    connOpts.keepAliveInterval = 20;
    connOpts.connectTimeout = 5;
    connOpts.cleansession = 1;
    connOpts.username = ctx.user ? ctx.user : "";
    connOpts.password = ctx.pass ? ctx.pass : "";

    // Paho: set Last Will before MQTTClient_connect(...)
    MQTTClient_willOptions willOpts = MQTTClient_willOptions_initializer;
    if (ctx.lwtTopic && ctx.lwtTopic[0]) {
        willOpts.topicName = const_cast<char*>(ctx.lwtTopic);
        willOpts.message   = const_cast<char*>(ctx.offlinePayload ? ctx.offlinePayload : "offline");
        willOpts.qos       = ctx.lwtQos;
        willOpts.retained  = ctx.lwtRetain ? 1 : 0;
        connOpts.will      = &willOpts;
    }

    int rc = MQTTClient_connect(ctx.client, &connOpts);
    if (rc != MQTTCLIENT_SUCCESS) {
        lprintf("MQTT connect failed rc=%d\n", rc);
        return false;
    }

	return mqttSubscribeAll(ctx, pahoSubscribeTopic);
}

// Call periodically (this is your Paho equivalent of loop processing)
// 
// Polls the MQTT connection and dispatches any received message to the
// configured processor. Intended to be invoked repeatedly from the main
// loop; performs no blocking work beyond a short (10ms) receive timeout.
// 
// Behavior:
//  - If the client or processor is not set up, does nothing.
//  - If the client is not currently connected, attempts a reconnect no more
//    often than every `reconnectIntervalMs` milliseconds (tracked via
//    ctx.lastReconnectAttemptMs), then returns without attempting to receive.
//  - Otherwise, polls for an incoming message with a short timeout.
//    - On a truncated topic name, logs a warning and frees any allocated
//      message/topic buffers.
//    - On any other non-success result (or a null message), silently frees
//      any allocated buffers and returns.
//    - On success, forwards the topic name/length and payload/length to
//      ctx.processor->processIncomingMQTTmsg(), then frees the message and
//      topic buffers.
// 
// Parameters:
//  ctx                 - MQTT context holding the client handle, processor,
//                         and reconnect bookkeeping state.
//  reconnectIntervalMs - Minimum interval, in milliseconds, between
//                         reconnect attempts while disconnected.
// 
// Notes:
//  - Ownership of `topicName` and `message` (allocated by the Paho MQTT C
//    client) is always released by this function before returning, on every
//    code path that receives them.
//  - `payloadLen`/`safeTopicLen` guard against negative lengths reported by
//    the library, falling back to strlen(topicName) when topicLen is not
//    positive.
static void pahoService(mqttContext& ctx, uint32_t reconnectIntervalMs)
{
    if (!ctx.client || !ctx.processor) return;

	if (!MQTTClient_isConnected(ctx.client)) {
		ctx.subscribed = false;
		if ((millis() - ctx.lastReconnectAttemptMs) >= reconnectIntervalMs) {
			ctx.lastReconnectAttemptMs = millis();
			(void)pahoConnectAndSubscribe(ctx);    // reconnect and subscribe if not connected at least reconnectIntervalMs milliseconds since last attempt
        }
		return;
	}

	if (!ctx.subscribed) {
		const uint32_t now = millis();
		if ((now - ctx.lastReconnectAttemptMs) >= reconnectIntervalMs) {
			ctx.lastReconnectAttemptMs = now;
			(void)pahoConnectAndSubscribe(ctx);
		}
		if (!ctx.subscribed) return;
	}

	int topicLen = 0;
	char* topicName             = nullptr;    // PAHO MQTTClient_receive() allocates this buffer for the topic name, which must be freed with MQTTClient_free() after use
    MQTTClient_message* message = nullptr;    // defined from PAHO MQTTClient.h as struct MQTTClient_message { ... }

    const int rc = MQTTClient_receive(ctx.client, &topicName, &topicLen, &message, 10);

    if (rc == MQTTCLIENT_TOPICNAME_TRUNCATED) {
        LOG_ERROR("MQTT receive: topic name truncated, dropping message\n");
        if (message) MQTTClient_freeMessage(&message);
        if (topicName) MQTTClient_free(topicName);
        return;
    }

    if (rc != MQTTCLIENT_SUCCESS || !message) {
        if (message) MQTTClient_freeMessage(&message);
        if (topicName) MQTTClient_free(topicName);
        return;
    }

    const char* payload = static_cast<const char*>(message->payload);
    const size_t payloadLen = (message->payloadlen > 0) ? (size_t)message->payloadlen : 0;
    const size_t safeTopicLen = (topicLen > 0)
        ? (size_t)topicLen
        : ((topicName != nullptr) ? strlen(topicName) : 0);

    (void)ctx.processor->processIncomingMQTTmsg(topicName, safeTopicLen, payload, payloadLen);

    MQTTClient_freeMessage(&message);
    MQTTClient_free(topicName);
}

static void pahoDestroy(mqttContext& ctx) {
    if (!ctx.client) return;
    if (MQTTClient_isConnected(ctx.client)) {
        MQTTClient_disconnect(ctx.client, 1000);
    }
    MQTTClient_destroy(&ctx.client);
    ctx.subscribed = false;
}

// Alarm publisher callback-compatible wrapper
static void mqttPublishWrapper(void* context, const char* topic, const char* payload) {
    mqttContext* ctx = static_cast<mqttContext*>(context);
    if (!ctx || !ctx->client || !topic || !payload) return;
    if (!MQTTClient_isConnected(ctx->client)) {
        lprintf("MQTT publish skipped, not connected\n");
        return;
    }

    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    pubmsg.payload = (void*)payload;
    pubmsg.payloadlen = (int)strlen(payload);
    pubmsg.qos = 1;
    pubmsg.retained = 0;

    MQTTClient_deliveryToken token = 0;
    const int rc = MQTTClient_publishMessage(ctx->client, topic, &pubmsg, &token);
    if (rc == MQTTCLIENT_SUCCESS) {
        (void)MQTTClient_waitForCompletion(ctx->client, token, 1000);
    }
    else {
        lprintf("MQTT publish failed rc=%d\n", rc);
    }
}

#else  // ARDUINO path (ESP32/ESP8266/etc. using PubSubClient)

// Underlying network transport used by PubSubClient
static WiFiClient g_wifiNetClient;

// PubSubClient requires a free function callback (no captures / no member fn),
// so we route through a single global mqttContext pointer.
static mqttContext* g_activeMqttCtx = nullptr;

// -------------------- PUBSUBCLIENT MESSAGE CALLBACK --------------------
static void arduinoMqttCallback(char* topic, byte* payload, unsigned int length) {
    if (!g_activeMqttCtx || !g_activeMqttCtx->processor) return;

    // PubSubClient payload is NOT null-terminated - treat as raw bytes
    g_activeMqttCtx->processor->processIncomingMQTTmsg(
        topic,
        strlen(topic),
        reinterpret_cast<const char*>(payload),
        static_cast<size_t>(length)
    );
}

// brokerAddress expected as plain host (e.g. "192.168.33.201"), brokerPort separately.
// If you keep a single "tcp://host:port" string like the Paho path, parse it before calling this.
static bool arduinoMqttInit(
    mqttContext& ctx,
    MqttProcessor& processor,
    const char* brokerHost,
    uint16_t brokerPort,
    const char* clientId,
    const char* user,
    const char* pass)
{
    static PubSubClient staticClient(g_wifiNetClient);  // one instance is enough for a single broker

    ctx.client = &staticClient;
    ctx.processor = &processor;

    snprintf(ctx.brokerAddressBuf, sizeof(ctx.brokerAddressBuf), "%s", brokerHost ? brokerHost : "");
    ctx.brokerAddress = ctx.brokerAddressBuf;   // now points at persistent storage owned by ctx, not a caller's stack buffer

    ctx.brokerPort = brokerPort;
    ctx.clientId = clientId;
    ctx.user = user;
    ctx.pass = pass;
    ctx.subscribed = false;
    ctx.lastReconnectAttemptMs = 0;

    g_activeMqttCtx = &ctx;  // needed by the free-function callback

    ctx.client->setServer(ctx.brokerAddress, brokerPort);
    ctx.client->setCallback(arduinoMqttCallback);
    ctx.client->setBufferSize(1024);   // increase if your JSON payloads are large; default is 256

    return true;
}

// -------------------- ARDUINO MQTT WRAPPER FUNCTIONS --------------------
static bool arduinoSubscribeTopic(mqttContext& ctx, const char* topic, int qos) {
    return ctx.client->subscribe(topic, static_cast<uint8_t>(qos));
}

static bool arduinoMqttConnectAndSubscribe(mqttContext& ctx) {
    if (!ctx.client) return false;
    if (ctx.client->connected())
        return ctx.subscribed || mqttSubscribeAll(ctx, arduinoSubscribeTopic);

    const char* user = ctx.user ? ctx.user : nullptr;
    const char* pass = ctx.pass ? ctx.pass : nullptr;

    LOG_DEBUG("MQTT connecting to broker %s:%u, clientId=%s, user=%s, password=%s\n",
        ctx.brokerAddress ? ctx.brokerAddress : "(null)",
        (unsigned)ctx.brokerPort,
        ctx.clientId ? ctx.clientId : "(null)",
        (user && user[0]) ? user : "(none)",
        (pass && pass[0]) ? "****" : "(none)");

    // Arduino PubSubClient: use connect overload with will
    bool connected = (user && user[0])
        ? ctx.client->connect(
            ctx.clientId, user, pass,
            (ctx.lwtTopic && ctx.lwtTopic[0]) ? ctx.lwtTopic : nullptr,
            ctx.lwtQos, ctx.lwtRetain,
            ctx.offlinePayload ? ctx.offlinePayload : "offline")
        : ctx.client->connect(
            ctx.clientId,
            (ctx.lwtTopic && ctx.lwtTopic[0]) ? ctx.lwtTopic : nullptr,
            ctx.lwtQos, ctx.lwtRetain,
            ctx.offlinePayload ? ctx.offlinePayload : "offline");

    if (!connected) {
        LOG_ERROR("MQTT connect failed, state=%d\n", ctx.client->state());
        return false;
    }

    LOG_INFO("MQTT stack connected to broker %s:%u\n", ctx.brokerAddress, (unsigned)ctx.brokerPort);


    return mqttSubscribeAll(ctx, arduinoSubscribeTopic);
}

 
// Call this frequently from loop()
// Gated by WiFi connectivity: MQTT activity (connect/reconnect/subscribe/loop)
// is only attempted while WiFi.status() == WL_CONNECTED. If WiFi drops while
// MQTT was connected, the MQTT client is explicitly disconnected so that once
// WiFi comes back, a full reconnect + re-subscribe sequence is performed
// (PubSubClient does not reliably self-detect a WiFi-level drop).
static void arduinoMqttService(mqttContext& ctx, uint32_t reconnectIntervalMs) {
    if (!ctx.client) return;

    if (WiFi.status() != WL_CONNECTED) {
        if (ctx.client->connected()) {
            LOG_WARNING("WiFi disconnected, dropping MQTT connection\n");
            ctx.client->disconnect();
            ctx.subscribed = false;
        }
        return;  // no MQTT activity at all while WiFi is down
    }

    if (!ctx.client->connected()) {
        const uint32_t now = millis();
        if ((now - ctx.lastReconnectAttemptMs) >= reconnectIntervalMs) {
            ctx.lastReconnectAttemptMs = now;
            (void)arduinoMqttConnectAndSubscribe(ctx);
        }
        return;
    }

    if (!ctx.subscribed) {
        const uint32_t now = millis();
        if ((now - ctx.lastReconnectAttemptMs) >= reconnectIntervalMs) {
            ctx.lastReconnectAttemptMs = now;
            (void)arduinoMqttConnectAndSubscribe(ctx);
        }
        if (!ctx.subscribed) return;
    }

    ctx.client->loop();  // processes incoming messages, triggers arduinoMqttCallback()
}

// Alarm publisher callback-compatible wrapper
static void mqttPublishWrapper(void* context, const char* topic, const char* payload) {
    mqttContext* ctx = static_cast<mqttContext*>(context);
    if (!ctx || !ctx->client || !topic || !payload) return;

    if (WiFi.status() != WL_CONNECTED) {
        LOG_WARNING("MQTT publish skipped, WiFi not connected\n");
        return;
    }

    if (!ctx->client->connected()) {
        lprintf("MQTT publish skipped, not connected\n");
        return;
    }

    if (!ctx->client->publish(topic, payload)) {
        lprintf("MQTT publish failed\n");
    }
    LOG_DEBUG("[MQTT] Topic: "); LOG_DEBUG(topic);
    LOG_DEBUG(", Payload: ");	LOG_DEBUG(payload);

}

#endif

// -------------------- PLATFORM-NEUTRAL ALIASES --------------------
// Allows alarm-core.cpp (and other callers) to use one set of names
// regardless of target platform.
#define MQTT_INIT      mqttInitFromUrl   // normalizes URL parsing internally

#ifndef ARDUINO
    #define MQTT_SERVICE   pahoService
    #define MQTT_DESTROY   pahoDestroy
#else
    #define MQTT_SERVICE   arduinoMqttService
    #define MQTT_DESTROY   arduinoMqttDestroy
#endif

inline void MqttProcessor::publish2broker(const char* payload, const char* topic, ...) {
    va_list args;
    va_start(args, topic);
    va_end(args);
}

// -------------------- BROKER URL PARSING (platform-neutral) --------------------
// Accepts URLs like "tcp://192.168.33.201:1883" or "192.168.33.201:1883" or
// just "192.168.33.201" (falls back to defaultPort).
struct MqttBrokerUrl {
    char     host[64];
    uint16_t port;
};

static bool parseMqttBrokerUrl(const char* url, MqttBrokerUrl& out, uint16_t defaultPort = 1883) {
    out.host[0] = '\0';
    out.port = defaultPort;
    if (!url || !*url) return false;

    // Skip scheme prefix ("tcp://", "ssl://", "mqtt://", etc.) if present
    const char* p = url;
    const char* schemeSep = strstr(p, "://");
    if (schemeSep) {
        p = schemeSep + 3;
    }

    const char* colon = strchr(p, ':');
    size_t hostLen = colon ? (size_t)(colon - p) : strlen(p);

    if (hostLen == 0 || hostLen >= sizeof(out.host)) {
        return false;
    }

    memcpy(out.host, p, hostLen);
    out.host[hostLen] = '\0';

    if (colon) {
        int parsedPort = atoi(colon + 1);
        if (parsedPort > 0 && parsedPort <= 65535) {
            out.port = static_cast<uint16_t>(parsedPort);
        }
    }

    return true;
}

// -------------------- UNIFORM MQTT_INIT WRAPPER --------------------
// Normalizes the signature difference between pahoInit (single URL string)
// and arduinoMqttInit (host + port). Both platforms are called the same way
// from alarm-core.cpp: MQTT_INIT(ctx, processor, brokerUrl, clientId, user, pass)
static bool mqttInitFromUrl(
    mqttContext& ctx,
    MqttProcessor& processor,
    const char* brokerUrl,
    const char* clientId,
    const char* user,
    const char* pass,
    const char* lwtTopic,
    const char* onlinePayload,
    const char* offlinePayload,
    int lwtQos,
    bool lwtRetain)
{
    // Store LWT/session payload config in shared context
    ctx.lwtTopic = lwtTopic;
    ctx.onlinePayload = onlinePayload ? onlinePayload : "online";
    ctx.offlinePayload = offlinePayload ? offlinePayload : "offline";
    ctx.lwtQos = lwtQos;
    ctx.lwtRetain = lwtRetain;

#ifndef ARDUINO
    MqttBrokerUrl parsed;
    if (!parseMqttBrokerUrl(brokerUrl, parsed)) {
        lprintf("Invalid MQTT broker URL: %s\n", brokerUrl ? brokerUrl : "(null)");
        return false;
    }
    return pahoInit(ctx, processor, brokerUrl, clientId, user, pass);
#else
    MqttBrokerUrl parsed;
    if (!parseMqttBrokerUrl(brokerUrl, parsed)) {
        lprintf("Invalid MQTT broker URL: %s\n", brokerUrl ? brokerUrl : "(null)");
        return false;
    }
    return arduinoMqttInit(ctx, processor, parsed.host, parsed.port, clientId, user, pass);
#endif
// After successful connect (both Paho + Arduino paths), publish ONLINE
    if (ctx.lwtTopic && ctx.lwtTopic[0]) {
#ifndef ARDUINO
        MQTTClient_message m = MQTTClient_message_initializer;
        m.payload = (void*)(ctx.onlinePayload ? ctx.onlinePayload : "online");
        m.payloadlen = (int)strlen((const char*)m.payload);
        m.qos = ctx.lwtQos;
        m.retained = ctx.lwtRetain ? 1 : 0;
        MQTTClient_deliveryToken t = 0;
        (void)MQTTClient_publishMessage(ctx.client, ctx.lwtTopic, &m, &t);
#else
    (void)ctx.client->publish(
        ctx.lwtTopic,
        ctx.onlinePayload ? ctx.onlinePayload : "online",
        ctx.lwtRetain);
#endif
    }
}
