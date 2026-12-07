/***************************************************************************
 *
 * Project         _____    __   ____   _      _
 *                (  _  )  /__\ (_  _)_| |_  _| |_
 *                 )(_)(  /(__)\  )( (_   _)(_   _)
 *                (_____)(__)(__)(__)  |_|    |_|
 *
 *
 * Copyright 2018-present, Leonid Stryzhevskyi <lganzzzo@gmail.com>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 ***************************************************************************/

#include "HttpTest.hpp"

#include "oatpp/web/protocol/http/Http.hpp"
#include "oatpp/web/protocol/http/outgoing/Request.hpp"
#include "oatpp/web/protocol/http/outgoing/Response.hpp"
#include "oatpp/data/stream/BufferStream.hpp"

namespace oatpp { namespace test { namespace web { namespace protocol { namespace http {

namespace {

  typedef oatpp::web::protocol::http::Headers Headers;

  oatpp::String writeHeaders(const Headers& headers) {
    oatpp::data::stream::BufferOutputStream stream;
    oatpp::web::protocol::http::Utils::writeHeaders(headers, &stream);
    return stream.toString();
  }

}

void HttpTest::onRun() {

  {
    Headers headers;
    headers.put("Content-Type", "text/plain");
    OATPP_ASSERT(writeHeaders(headers) == "Content-Type: text/plain\r\n")
  }

  { // CRLF in a header value must not be written out as extra header lines
    Headers headers;
    headers.put("Location", "/redirect\r\nX-Injected: injected");
    bool thrown = false;
    try {
      writeHeaders(headers);
    } catch (const std::runtime_error&) {
      thrown = true;
    }
    OATPP_ASSERT(thrown)
  }

  { // A lone LF breaks the message framing too
    Headers headers;
    headers.put("X-Echo", "value\ninjected");
    bool thrown = false;
    try {
      writeHeaders(headers);
    } catch (const std::runtime_error&) {
      thrown = true;
    }
    OATPP_ASSERT(thrown)
  }

  { // CRLF in a header name
    Headers headers;
    headers.put("X-Name\r\nX-Injected", "value");
    bool thrown = false;
    try {
      writeHeaders(headers);
    } catch (const std::runtime_error&) {
      thrown = true;
    }
    OATPP_ASSERT(thrown)
  }

  { // Response must not be splittable through a header value
    auto response = oatpp::web::protocol::http::outgoing::Response::createShared(
      oatpp::web::protocol::http::Status::CODE_302, nullptr);
    response->putHeader("Location", "/\r\n\r\nHTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nhi");
    oatpp::data::stream::BufferOutputStream stream;
    oatpp::data::stream::BufferOutputStream headersOutBuffer;
    bool thrown = false;
    try {
      response->send(&stream, &headersOutBuffer, nullptr);
    } catch (const std::runtime_error&) {
      thrown = true;
    }
    OATPP_ASSERT(thrown)
    OATPP_ASSERT(stream.getCurrentPosition() == 0)
  }

  { // Request must not be splittable through the request target
    auto request = oatpp::web::protocol::http::outgoing::Request::createShared(
      "GET", "users?name=a\r\nX-Injected: injected", {}, nullptr);
    oatpp::data::stream::BufferOutputStream stream;
    bool thrown = false;
    try {
      request->send(&stream);
    } catch (const std::runtime_error&) {
      thrown = true;
    }
    OATPP_ASSERT(thrown)
    OATPP_ASSERT(stream.getCurrentPosition() == 0)
  }

}

}}}}}
