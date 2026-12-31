// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "LocalHttp.h"

#include <cerrno>
#include <cstring>

#if JUCE_MAC || JUCE_LINUX
 #include <fcntl.h>
 #include <sys/socket.h>
#endif

namespace cnoidal::assist
{

namespace
{
    double now() noexcept                           { return juce::Time::getMillisecondCounterHiRes(); }
    constexpr int kSliceMs = 50;                    // how often a wait looks at cancel() and the clock

    // What arrives is whatever the other end sent, and that need not be text. juce::String takes
    // UTF-8 on trust: given a byte that starts a sequence the rest of which is not there, it reads
    // on past the end of the data, and that has ended the host. So nothing goes into a String
    // before it has passed here.
    bool isText (const char* data, size_t size) noexcept
    {
        return size == 0 || (std::memchr (data, 0, size) == nullptr && juce::CharPointer_UTF8::isValidString (data, (int) size));
    }

    // For a body: what is not text is read with a '?' for each byte outside plain ASCII, so that
    // a reply with one damaged character is still a reply.
    juce::String textFrom (const char* data, size_t size)
    {
        if (isText (data, size))
            return juce::String::fromUTF8 (data, (int) size);
        std::string plain (data, size);
        for (char& c : plain)
            if (c == 0 || (unsigned char) c >= 0x80)
                c = '?';
        return juce::String::fromUTF8 (plain.data(), (int) plain.size());
    }
}

// Writing to a connection the other end has closed raises SIGPIPE, which ends the whole program
// unless something has said otherwise, and the program here is the host. JUCE's own write does
// not say otherwise, so these do: on macOS the socket is told never to raise it, on Linux each
// write is.
void quietWhenClosed (juce::StreamingSocket& socket) noexcept
{
   #if JUCE_MAC
    int one = 1;
    ::setsockopt (socket.getRawSocketHandle(), SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof (one));
   #else
    juce::ignoreUnused (socket);
   #endif
}

int sendQuietly (juce::StreamingSocket& socket, const char* data, int size) noexcept
{
   #if JUCE_LINUX
    return (int) ::send (socket.getRawSocketHandle(), data, (size_t) size, MSG_NOSIGNAL);
   #else
    return socket.write (data, size);
   #endif
}

namespace
{
    // While the request is written the socket does not block (a connected socket does, and a
    // blocking write waits until there is room for all it was given: a request larger than the
    // system's buffers, to a server that has stopped reading, waited there for good, out of reach
    // of CANCEL and of the time limits). macOS does not take MSG_DONTWAIT for this, so the socket
    // itself is told, and put back as it was for the reading.
    struct NotBlocking
    {
        explicit NotBlocking (juce::StreamingSocket& socket) noexcept
        {
           #if JUCE_MAC || JUCE_LINUX
            handle = socket.getRawSocketHandle();
            flags = handle >= 0 ? ::fcntl (handle, F_GETFL, 0) : -1;
            if (flags >= 0)
                ::fcntl (handle, F_SETFL, flags | O_NONBLOCK);
           #else
            juce::ignoreUnused (socket);
           #endif
        }
        ~NotBlocking()
        {
           #if JUCE_MAC || JUCE_LINUX
            if (flags >= 0)
                ::fcntl (handle, F_SETFL, flags);
           #endif
        }
        int handle = -1, flags = -1;
    };

    // Writes what the socket takes now, without waiting for room: the bytes written, 0 when it
    // takes nothing yet, -1 when the connection has failed.
    int sendWithoutWaiting (juce::StreamingSocket& socket, const char* data, int size) noexcept
    {
       #if JUCE_MAC || JUCE_LINUX
        for (;;)
        {
           #if JUCE_LINUX
            const auto n = ::send (socket.getRawSocketHandle(), data, (size_t) size, MSG_DONTWAIT | MSG_NOSIGNAL);
           #else
            const auto n = ::send (socket.getRawSocketHandle(), data, (size_t) size, MSG_DONTWAIT);     // (SIGPIPE: see quietWhenClosed)
           #endif
            if (n >= 0)
                return (int) n;
            if (errno == EINTR)
                continue;
            return errno == EAGAIN || errno == EWOULDBLOCK ? 0 : -1;
        }
       #else
        return socket.write (data, juce::jmin (size, 4096));     // small pieces, each of which a socket ready for writing takes at once
       #endif
    }
}

LocalHttp::LocalHttp (int p, Limits l) : port (p), limits (l)
{
}

LocalHttp::~LocalHttp()
{
    socket.close();
}

bool LocalHttp::fail (Problem p)
{
    if (trouble == Problem::none)
        trouble = p;
    return false;
}

juce::String LocalHttp::describe() const
{
    switch (trouble)
    {
        case Problem::none:      return {};
        case Problem::noAnswer:  return "nothing answers on port " + juce::String (port);
        case Problem::timedOut:  return "it stopped answering";
        case Problem::cutOff:    return "the connection ended in the middle of its answer";
        case Problem::tooLong:   return "its answer was far longer than any it should send";
        case Problem::malformed: return "its answer was not understood";
        case Problem::cancelled: return "cancelled";
    }
    return {};
}

juce::String LocalHttp::header (const juce::String& name) const
{
    return headers.getValue (name.toLowerCase(), {});
}

// ---------------------------------------------------------------------------------------------
bool LocalHttp::send (const juce::String& method, const juce::String& path, const juce::StringArray& extra, const juce::String& content)
{
    deadline = limits.totalMs > 0 ? now() + limits.totalMs : 0.0;
    if (stopping())
        return fail (Problem::cancelled);
    if (port <= 0 || port > 65535)
        return fail (Problem::noAnswer);

    // The address is fixed: this client talks to this computer and to nothing else.
    if (! socket.connect ("127.0.0.1", port, juce::jmax (1, limits.connectMs)))
        return fail (Problem::noAnswer);
    quietWhenClosed (socket);

    const std::string payload = content.toStdString();
    juce::String head;
    head << method << " " << path << " HTTP/1.1\r\n"
         << "Host: 127.0.0.1:" << port << "\r\n"
         << "Connection: close\r\n"
         << "Accept: */*\r\n";
    for (const auto& h : extra)
        if (h.isNotEmpty() && ! h.containsAnyOf ("\r\n"))
            head << h << "\r\n";
    if (! payload.empty() || method == "POST")
        head << "Content-Length: " << (juce::int64) payload.size() << "\r\n";
    head << "\r\n";

    const std::string request = head.toStdString() + payload;
    {
        const NotBlocking writing (socket);              // (until the request is written)
        for (size_t sent = 0; sent < request.size();)
        {
            if (stopping())
                return fail (Problem::cancelled);
            if (deadline > 0.0 && now() > deadline)
                return fail (Problem::timedOut);
            const int ready = socket.waitUntilReady (false, kSliceMs);
            if (ready < 0)
                return fail (Problem::cutOff);
            if (ready == 0)
                continue;
            const int n = sendWithoutWaiting (socket, request.data() + sent, (int) juce::jmin<size_t> (request.size() - sent, 65536));
            if (n < 0)
                return fail (Problem::cutOff);
            sent += (size_t) n;                                 // (0: it took nothing after all; the next wait says when it will)
        }
    }

    // ---- the status line and the headers
    std::string line;
    size_t headerBytes = 0;
    if (! rawLine (line, limits.headerBytes))
        return fail (trouble == Problem::none ? Problem::cutOff : trouble);
    headerBytes += line.size();

    if (! isText (line.data(), line.size()))
        return fail (Problem::malformed);
    const juce::String statusLine = juce::String::fromUTF8 (line.data(), (int) line.size()).trim();
    if (! statusLine.startsWith ("HTTP/1."))
        return fail (Problem::malformed);
    statusCode = statusLine.fromFirstOccurrenceOf (" ", false, false).trim().getIntValue();
    if (statusCode < 100 || statusCode > 999)
        return fail (Problem::malformed);

    for (;;)
    {
        if (! rawLine (line, limits.headerBytes - juce::jmin (headerBytes, limits.headerBytes)))
            return fail (trouble == Problem::none ? Problem::cutOff : trouble);
        headerBytes += line.size() + 2;
        if (headerBytes > limits.headerBytes)
            return fail (Problem::tooLong);
        if (line.empty())
            break;
        if (! isText (line.data(), line.size()))
            return fail (Problem::malformed);
        const juce::String h = juce::String::fromUTF8 (line.data(), (int) line.size());
        const int colon = h.indexOfChar (':');
        if (colon <= 0)
            return fail (Problem::malformed);
        headers.set (h.substring (0, colon).trim().toLowerCase(), h.substring (colon + 1).trim());
    }

    if (header ("transfer-encoding").containsIgnoreCase ("chunked"))
        framing = Framing::chunked;
    else if (const juce::String length = header ("content-length"); length.isNotEmpty())
    {
        if (! length.containsOnly ("0123456789"))
            return fail (Problem::malformed);
        framing = Framing::length;
        left = length.getLargeIntValue();
        bodyDone = left == 0;
    }
    else
        framing = Framing::untilClosed;
    return true;
}

// ---------------------------------------------------------------------------------------------
// What has been used of a buffer is let go of: all of it once it is all used, and the front of it
// once that is more than a little. (Kept until it was all used, a stream whose reads never ended
// on a line end kept every byte the server sent: gigabytes in seconds.)
static void dropUsed (std::string& buffer, size_t& used)
{
    if (used > 0 && (used == buffer.size() || used >= 64 * 1024))
    {
        buffer.erase (0, used);
        used = 0;
    }
}

bool LocalHttp::fill()
{
    if (closed)
        return false;
    const double quietUntil = now() + juce::jmax (1, limits.quietMs);
    for (;;)
    {
        if (stopping())
            return fail (Problem::cancelled);
        const double t = now();
        if (t > quietUntil || (deadline > 0.0 && t > deadline))
            return fail (Problem::timedOut);

        const int ready = socket.waitUntilReady (true, kSliceMs);
        if (ready < 0)
        {
            closed = true;
            return false;
        }
        if (ready == 0)
            continue;

        char piece[16384];
        const int n = socket.read (piece, (int) sizeof (piece), false);
        if (n <= 0)
        {
            closed = true;                          // ready to read, and nothing there: the other end has closed
            return false;
        }
        dropUsed (raw, rawPos);
        raw.append (piece, (size_t) n);
        return true;
    }
}

bool LocalHttp::rawLine (std::string& line, size_t limit)
{
    for (;;)
    {
        const size_t end = raw.find ('\n', rawPos);
        if (end != std::string::npos)
        {
            if (end - rawPos > limit)
                return fail (Problem::tooLong);
            line.assign (raw, rawPos, end - rawPos);
            if (! line.empty() && line.back() == '\r')
                line.pop_back();
            rawPos = end + 1;
            return true;
        }
        if (raw.size() - rawPos > limit)
            return fail (Problem::tooLong);
        if (! fill())
            return false;
    }
}

bool LocalHttp::moreBody()
{
    if (bodyDone || trouble != Problem::none)
        return false;

    // Moves what has arrived of the body (no more than `left` of it when the length is known) to
    // `body`, waiting for more if nothing has arrived.
    const auto take = [this] (bool counted)
    {
        if (rawPos == raw.size() && ! fill())
            return false;
        const juce::int64 most = counted ? left : std::numeric_limits<juce::int64>::max();
        const size_t n = (size_t) juce::jmin<juce::int64> (most, (juce::int64) (raw.size() - rawPos));
        dropUsed (body, bodyPos);
        body.append (raw, rawPos, n);
        rawPos += n;
        if (counted)
            left -= (juce::int64) n;
        bodyReceived += (juce::int64) n;
        if (limits.streamBytes > 0 && bodyReceived > (juce::int64) limits.streamBytes)
            return fail (Problem::tooLong);
        return true;
    };

    switch (framing)
    {
        case Framing::length:
            if (left <= 0)
            {
                bodyDone = true;
                return false;
            }
            if (! take (true))
                return fail (trouble == Problem::none ? Problem::cutOff : trouble);
            return true;

        case Framing::chunked:
            if (left <= 0)
            {
                std::string line;
                if (! firstChunk && (! rawLine (line, 2) || ! line.empty()))           // the end of the chunk before
                    return fail (trouble == Problem::none ? Problem::cutOff : trouble);
                firstChunk = false;
                if (! rawLine (line, 1024))
                    return fail (trouble == Problem::none ? Problem::cutOff : trouble);
                if (! isText (line.data(), line.size()))
                    return fail (Problem::malformed);
                const juce::String size = juce::String::fromUTF8 (line.data(), (int) line.size()).upToFirstOccurrenceOf (";", false, false).trim();
                if (size.isEmpty() || size.length() > 12 || ! size.containsOnly ("0123456789abcdefABCDEF"))
                    return fail (Problem::malformed);
                left = size.getHexValue64();
                if (left == 0)
                {
                    for (int trailers = 0; trailers < 64; ++trailers)                 // the trailer, if any, then the end
                        if (! rawLine (line, 8192) || line.empty())
                            break;
                    trouble = trouble == Problem::cutOff ? Problem::none : trouble;   // a server may close before the last line end
                    bodyDone = true;
                    return false;
                }
            }
            if (! take (true))
                return fail (trouble == Problem::none ? Problem::cutOff : trouble);
            return true;

        case Framing::untilClosed:
            if (! take (false))
            {
                if (trouble == Problem::none)
                    bodyDone = true;                // the server closing the connection is how this body ends
                return false;
            }
            return true;
    }
    return false;
}

bool LocalHttp::readAll (juce::String& out)
{
    while (moreBody())
        if (body.size() - bodyPos > limits.bodyBytes)
            return fail (Problem::tooLong);
    if (trouble != Problem::none)
        return false;
    out = textFrom (body.data() + bodyPos, body.size() - bodyPos);
    bodyPos = body.size();
    return true;
}

bool LocalHttp::readLine (juce::String& line)
{
    for (size_t searched = bodyPos;;)
    {
        const size_t end = body.find ('\n', searched);
        if (end != std::string::npos)
        {
            size_t stop = end;
            if (stop > bodyPos && body[stop - 1] == '\r')
                --stop;
            line = textFrom (body.data() + bodyPos, stop - bodyPos);
            bodyPos = end + 1;
            return true;
        }
        if (body.size() - bodyPos > limits.lineBytes)
            return fail (Problem::tooLong);

        const size_t offset = body.size() - bodyPos;            // (moreBody may move what is left to the front)
        if (! moreBody())
        {
            if (trouble != Problem::none)
                return false;
            if (body.size() > bodyPos)                          // a last line with no line end
            {
                line = textFrom (body.data() + bodyPos, body.size() - bodyPos);
                bodyPos = body.size();
                return true;
            }
            return false;
        }
        searched = bodyPos + offset;
    }
}

// ---------------------------------------------------------------------------------------------
int localGet (int port, const juce::String& path, const juce::String& key, juce::String* body, LocalHttp::Limits limits)
{
    LocalHttp http (port, limits);
    juce::StringArray headers;
    if (key.isNotEmpty())
        headers.add ("Authorization: Bearer " + key);
    if (! http.send ("GET", path, headers))
        return 0;
    juce::String text;
    if (! http.readAll (text))
        return 0;                                   // an answer that cannot be read whole does not count as one
    if (body != nullptr)
        *body = text;
    return http.status();
}

} // namespace cnoidal::assist
