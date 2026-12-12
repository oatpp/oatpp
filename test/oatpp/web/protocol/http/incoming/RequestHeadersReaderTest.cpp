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

#include "RequestHeadersReaderTest.hpp"

#include "oatpp/web/protocol/http/incoming/RequestHeadersReader.hpp"
#include "oatpp/data/stream/BufferStream.hpp"
#include "oatpp/data/stream/StreamBufferedProxy.hpp"

namespace oatpp { namespace test { namespace web { namespace protocol { namespace http { namespace incoming {

namespace {

typedef oatpp::web::protocol::http::incoming::RequestHeadersReader RequestHeadersReader;

RequestHeadersReader::Result readHeaders(const oatpp::String& raw,
                                         oatpp::data::stream::BufferOutputStream& headersBuffer,
                                         oatpp::web::protocol::http::HttpError::Info& error)
{
  auto source = std::make_shared<oatpp::data::stream::BufferInputStream>(raw);
  oatpp::data::share::MemoryLabel buffer(std::make_shared<std::string>(4096, 0));
  auto stream = oatpp::data::stream::InputStreamBufferedProxy::createShared(source, buffer);
  RequestHeadersReader reader(&headersBuffer, 2048, 4096);
  return reader.readHeaders(stream.get(), error);
}

}

void RequestHeadersReaderTest::onRun() {

  { // well-formed request

    oatpp::data::stream::BufferOutputStream headersBuffer(4096);
    oatpp::web::protocol::http::HttpError::Info error;

    auto result = readHeaders("POST /resource HTTP/1.1\r\n"
                              "Host: localhost\r\n"
                              "Content-Length: 2\r\n"
                              "\r\n"
                              "hi",
                              headersBuffer, error);

    OATPP_ASSERT(error.status.code == 0)
    OATPP_ASSERT(result.startingLine.method.toString() == "POST")
    OATPP_ASSERT(result.startingLine.path.toString() == "/resource")
    OATPP_ASSERT(result.startingLine.protocol.toString() == "HTTP/1.1")
    OATPP_ASSERT(result.headers.getSize() == 2)
    OATPP_ASSERT(result.headers.get("Host") == "localhost")
    OATPP_ASSERT(result.headers.get("Content-Length") == "2")

  }

  { // a field line without ':' must be rejected, not merged with the next field name

    oatpp::data::stream::BufferOutputStream headersBuffer(4096);
    oatpp::web::protocol::http::HttpError::Info error;

    auto result = readHeaders("POST /resource HTTP/1.1\r\n"
                              "Host: localhost\r\n"
                              "X-No-Colon\r\n"
                              "Content-Length: 2\r\n"
                              "\r\n"
                              "hi",
                              headersBuffer, error);

    OATPP_ASSERT(error.status.code == 400)
    OATPP_ASSERT(result.headers.getSize() == 1)
    OATPP_ASSERT(result.headers.get("Content-Length") == nullptr)

  }

  { // request target must not be taken across the end of the request line

    oatpp::data::stream::BufferOutputStream headersBuffer(4096);
    oatpp::web::protocol::http::HttpError::Info error;

    auto result = readHeaders("GET /resource\r\n"
                              "Host: local host\r\n"
                              "\r\n",
                              headersBuffer, error);

    OATPP_ASSERT(error.status.code == 400)
    OATPP_ASSERT(result.startingLine.path == nullptr)
    OATPP_ASSERT(result.headers.getSize() == 0)

  }

  { // request line with no ' ' at all

    oatpp::data::stream::BufferOutputStream headersBuffer(4096);
    oatpp::web::protocol::http::HttpError::Info error;

    auto result = readHeaders("NOTHTTP\r\n"
                              "Host: localhost\r\n"
                              "\r\n",
                              headersBuffer, error);

    OATPP_ASSERT(error.status.code == 400)
    OATPP_ASSERT(result.startingLine.method == nullptr)

  }

}

}}}}}}
