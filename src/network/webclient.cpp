#include "network/webclient.h"
#include <ArduinoJson.h>
#include "../logger.h"
#include  "certs.h"

#include <WiFiClientSecure.h>
#include <HTTPClient.h>

/*HttpResponse sendGetRequest(const String& url, const std::map<String, String>& headers) {
  HTTPClient http;
  http.begin(url);
  http.setTimeout(7000);

  for (const auto& header : headers) {
    http.addHeader(header.first, header.second);
  }

  int httpResponseCode = http.GET();
  String responseBody = "";

  if (httpResponseCode > 0) {
    responseBody = http.getString();
  }

  http.end();
  return {httpResponseCode, responseBody};
}*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <map>

HTTPClient http;
const int CONNECT_TIMEOUT = 3000;
const int TIMEOUT = 7000;

HttpResponse sendGetRequest(
    const String& url,
    const std::map<String, String>& headers,
    const std::map<String, String>& params
) {
    static unsigned long requestId = 0;
    const unsigned long id = ++requestId;
    const unsigned long requestStart = millis();

    const String requestUrl = buildUrl(url, params);

    logDebug((String)"\n========== HTTP GET #" + id + " START ==========");
    logDebug((String)"[HTTP] URL: " + requestUrl);
    logDebug((String)"[HTTP] WiFi status: " + WiFi.status());
    logDebug((String)"[HTTP] RSSI: " + WiFi.RSSI() + " dBm");
    logDebug((String)"[HTTP] Free heap: " + ESP.getFreeHeap());

    WiFiClient plainClient;
    WiFiClientSecure secureClient;

    bool beginOk = false;

    if (requestUrl.startsWith("https://")) {
        //Client.setInsecure(); // Diagnostic only; use CA certificate in production.
        secureClient.setCACert(ROOT_CA_CERT);
        beginOk = http.begin(secureClient, requestUrl);
    } else if (requestUrl.startsWith("http://")) {
        beginOk = http.begin(plainClient, requestUrl);
    } else {
        logDebug((String)"[HTTP] #" + id + " Unsupported URL scheme");
        return {-1, ""};
    }

    if (!beginOk) {
        logDebug((String)"[HTTP] #" + id + " begin() FAILED");
        return {-1, ""};
    }

    http.setConnectTimeout(CONNECT_TIMEOUT);
    http.setTimeout(TIMEOUT);
    http.setReuse(false);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    for (const auto& header : headers) {
        http.addHeader(header.first, header.second);
    }

    const unsigned long getStart = millis();
    const int httpResponseCode = http.GET();
    const unsigned long getElapsed = millis() - getStart;

    logDebug((String)"[HTTP] #" + id + " GET -> " + httpResponseCode + " in " + getElapsed + " ms");

    String responseBody;

    if (httpResponseCode > 0) {
        responseBody = http.getString();
        logDebug((String)"[HTTP] #" + id + " body length: " + responseBody.length());
    } else {
        logDebug((String)"[HTTP] #" + id + " Error: " + http.errorToString(httpResponseCode));
        logDebug((String)"[HTTP] #" + id + " RSSI: " + WiFi.RSSI() + " dBm");
        logDebug((String)"[HTTP] #" + id + " WiFi status: " + WiFi.status());
        logDebug((String)"[HTTP] #" + id + " Free heap: " + ESP.getFreeHeap());
    }

    http.end();

    logDebug((String)"[HTTP] #" + id + " Total elapsed: " + (millis() - requestStart) + " ms");
    logDebug((String)"========== HTTP GET #" + id + " END ==========");

    return {httpResponseCode, responseBody};
}

HttpResponse sendPostRequest(
    const String& url,
    const std::map<String, String>& headers,
    const String& body
) {
    static unsigned long requestId = 0;
    const unsigned long id = ++requestId;
    const unsigned long requestStart = millis();

    logDebug((String)"\n========== HTTP POST #" + id + " START ==========");
    logDebug((String)"[HTTP] URL: " + url);
    logDebug((String)"[HTTP] Body length: " + body.length());
    logDebug((String)"[HTTP] WiFi status: " + WiFi.status());
    logDebug((String)"[HTTP] RSSI: " + WiFi.RSSI() + " dBm");
    logDebug((String)"[HTTP] Free heap: " + ESP.getFreeHeap());

    WiFiClient plainClient;
    WiFiClientSecure secureClient;

    bool beginOk = false;

    if (url.startsWith("https://")) {
        //secureClient.setInsecure(); // Diagnostic only; configure CA certificate in production.
        secureClient.setCACert(ROOT_CA_CERT);
        beginOk = http.begin(secureClient, url);
    } else if (url.startsWith("http://")) {
        beginOk = http.begin(plainClient, url);
    } else {
        logDebug((String)"[HTTP] #" + id + " Unsupported URL scheme");
        return {-1, ""};
    }

    if (!beginOk) {
        logDebug((String)"[HTTP] #" + id + " begin() FAILED");
        return {-1, "Invalid URL"};
    }

    http.setConnectTimeout(CONNECT_TIMEOUT);
    http.setTimeout(TIMEOUT);
    http.setReuse(false);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    for (const auto& header : headers) {
        http.addHeader(header.first, header.second);
    }

    const unsigned long postStart = millis();
    const int httpResponseCode = http.POST(body);
    const unsigned long postElapsed = millis() - postStart;

    logDebug((String)"[HTTP] #" + id + " POST -> " + httpResponseCode + " in " + postElapsed + " ms");

    String responseBody;

    if (httpResponseCode > 0) {
        responseBody = http.getString();
        logDebug((String)"[HTTP] #" + id + " Response body length: " + responseBody.length());
        logDebug((String)"[HTTP] #" + id + " Response: " + responseBody);
    } else {
        logDebug((String)"[HTTP] #" + id + " Error: " + http.errorToString(httpResponseCode));
        logDebug((String)"[HTTP] #" + id + " RSSI: " + WiFi.RSSI() + " dBm");
        logDebug((String)"[HTTP] #" + id + " WiFi status: " + WiFi.status());
        logDebug((String)"[HTTP] #" + id + " Free heap: " + ESP.getFreeHeap());
    }

    http.end();

    logDebug((String)"[HTTP] #" + id + " Total elapsed: " + (millis() - requestStart) + " ms");
    logDebug((String)"========== HTTP POST #" + id + " END ==========");

    return {httpResponseCode, responseBody};
}

bool stringToJson(DynamicJsonDocument& targetDoc, const String& sourceStr) {
  DeserializationError error = deserializeJson(targetDoc, sourceStr);
    
  if (error) {
      logWarn((String)"Failed to parse JSON: " + error.c_str());
      return false;
  }
  
  return true;
}

String buildUrl(const String& url, const std::map<String, String>& params) {
    if (params.empty()) {
        return url;
    }

    String result = url;

    // Determine separator:
    // '?' if URL has no query
    // '&' if URL already has query parameters
    // No separator if URL ends with '?' or '&'
    if (!result.endsWith("?") && !result.endsWith("&")) {
        result += (result.indexOf('?') >= 0) ? "&" : "?";
    }

    bool first = true;

    for (const auto& param : params) {
        if (!first) {
            result += "&";
        }

        result += urlEncode(param.first);
        result += "=";
        result += urlEncode(param.second);

        first = false;
    }

    return result;
}

String urlEncode(const String& value) {
    static const char hex[] = "0123456789ABCDEF";

    String encoded;
    encoded.reserve(value.length() * 3);

    for (size_t i = 0; i < value.length(); i++) {
        uint8_t c = static_cast<uint8_t>(value[i]);

        // RFC 3986 unreserved characters
        if (
            (c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~'
        ) {
            encoded += static_cast<char>(c);
        } else {
            encoded += '%';
            encoded += hex[c >> 4];
            encoded += hex[c & 0x0F];
        }
    }

    return encoded;
}