#ifndef HTTP_CLIENT_WRAPPER_H
#define HTTP_CLIENT_WRAPPER_H

#include <Arduino.h>
#include <HTTPClient.h>
#include <map>
#include <ArduinoJson.h>

struct HttpResponse {
    int statusCode;
    String responseBody;
};

// Function prototypes
HttpResponse sendGetRequest(const String& url, const std::map<String, String>& headers, const std::map<String, String>& params);
HttpResponse sendPostRequest(const String& url, const std::map<String, String>& headers, const String& body);
bool stringToJson(DynamicJsonDocument& targetDoc, const String& sourceStr);
String buildUrl(const String& url, const std::map<String, String>& params);
String urlEncode(const String& value);


#endif // HTTP_CLIENT_WRAPPER_H
