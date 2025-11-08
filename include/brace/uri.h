//////////////////////////////////////////////////////////////////////
//
// Copyright (c) 2023 Jeffrey K. Bienstadt
//
// This file is part of the brace C++ library.
//
// Distributed under the MIT software license, see the accompanying
// file LICENSE or http://www.opensource.org/licenses/mit-license.php.
//////////////////////////////////////////////////////////////////////

/// \file uri.h
///
/// \author Jeff Bienstadt
#ifndef BRACE_LIB_URI_INC
#define BRACE_LIB_URI_INC

#include <algorithm>
#include <cctype>
#include <charconv>
#include <functional>
#include <locale>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>


namespace brace {

/// \brief  Represents a Uri error condition.
class UriError : public std::runtime_error
{
public:
    /// \brief  Construct a UriError object with a message as a std::string
    /// \param msg  Message describing the error.
    explicit UriError(const std::string &msg)
      : std::runtime_error(msg)
    {}

    /// \brief  Construct a UriError object with a message as a char pointer
    /// \param msg  Message describing the error.
    explicit UriError(const char *msg)
      : std::runtime_error(msg)
    {}

    /// \brief  Copy constructor.
    /// \param  other UriError object to copy
    UriError(const UriError &other) = default;

    /// \brief  Assign the contents with those of other.
    /// \param other    A UriError to assign from.
    /// \return *this
    UriError &operator=(const UriError &other) noexcept = default;
};

/// \brief  The Uri class represents a Uniform Resource Identifier (URI)
///         as described in RFC 3986 (https://www.rfc-editor.org/rfc/rfc3986.html)
class Uri
{
private:
    static constexpr int port_default{-1};

    // We define characteristices for various characters,
    // such as whether a character is the the "unreserved"
    // set (letters, digits, '-', '.', '_', '~').
    // While we at it, we also provide characteristics for
    // re-implementations of standard character classification
    // functions such as is_xdigit. This is largely because
    // the standard functions use the currently set locale,
    // while we're only interested in ASCII, regardless of
    // whether another locale has been set.
    static constexpr unsigned short ALPHA       = 0x0001;
    static constexpr unsigned short DIGIT       = 0x0002;
    static constexpr unsigned short XDIGIT      = 0x0004;
    static constexpr unsigned short WHITE       = 0x0008;
    static constexpr unsigned short SPACE       = 0x0010;
    static constexpr unsigned short UNRESERVED  = 0x0020;
    static constexpr unsigned short GEN_DELIM   = 0x0040;
    static constexpr unsigned short SUB_DELIM   = 0x0080;
    //static constexpr unsigned short RESERVED    = 0x0100;
    static constexpr unsigned short SCHEME      = 0x0200;
    static constexpr unsigned short USER_INFO   = 0x0400;
    static constexpr unsigned short AUTHORITY   = 0x0800;
    static constexpr unsigned short PATH        = 0x1000;
    static constexpr unsigned short QUERY       = 0x2000;
    static constexpr unsigned short FRAGMENT    = 0x4000;

    /// \brief  Determine whether a given character has the specified properties.
    /// \return \c true if the given character has the specified properties, \c false otherwise.
    [[nodiscard]] static bool has_char_props(unsigned char ch, unsigned short props) noexcept
    {
        static unsigned short   properties[256] = {
            /* ctrl */ 0, 0, 0, 0, 0, 0, 0, 0, 0,
            /* htab */ WHITE,
            /* lf   */ WHITE,
            /* vtab */ WHITE,
            /* ff   */ WHITE,
            /* cr   */ WHITE,
            /* ctrl */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            /* space*/ WHITE | SPACE,
            /* !    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* "    */ 0,
            /* #    */ GEN_DELIM,
            /* $    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* %    */ USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* &    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* '    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* (    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* )    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* *    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* +    */ SUB_DELIM | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* ,    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* -    */ UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* .    */ UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* /    */ GEN_DELIM | PATH | QUERY | FRAGMENT,
            /* 0    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* 1    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* 2    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* 3    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* 4    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* 5    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* 6    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* 7    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* 8    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* 9    */ DIGIT | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* :    */ GEN_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* ;    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* <    */ 0,
            /* =    */ SUB_DELIM | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* >    */ 0,
            /* ?    */ GEN_DELIM | QUERY | FRAGMENT,
            /* @    */ GEN_DELIM | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* A    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* B    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* C    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* D    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* E    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* F    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* G    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* H    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* I    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* J    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* K    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* L    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* M    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* N    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* O    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* P    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* Q    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* R    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* S    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* T    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* U    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* V    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* W    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* X    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* Y    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* Z    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* [    */ GEN_DELIM | AUTHORITY,
            /* \    */ 0,
            /* ]    */ GEN_DELIM | AUTHORITY,
            /* ^    */ 0,
            /* _    */ UNRESERVED | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* `    */ 0,
            /* a    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* b    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* c    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* d    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* e    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* f    */ ALPHA | XDIGIT | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* g    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* h    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* i    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* j    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* k    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* l    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* m    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* n    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* o    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* p    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* q    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* r    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* s    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* t    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* u    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* v    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* w    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* x    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* y    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* z    */ ALPHA | UNRESERVED | SCHEME | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* {    */ 0,
            /* |    */ 0,
            /* }    */ 0,
            /* ~    */ UNRESERVED | USER_INFO | AUTHORITY | PATH | QUERY | FRAGMENT,
            /* del  */ 0
            // Rest are all initialized to zero
        };

        return (properties[ch] & props) == props;
    }

    /// \brief  Convert a lower-case character to upper-case.
    /// \param c    The character to convert.
    /// \return The upper-case version of c, or c if c is not lower-case.
    [[nodiscard]] static char to_upper(unsigned char c) noexcept
    {
        return (c >= 'a' && c <= 'z') ? c - 'a' + 'A' : c;
    }

    /// \brief  Convert a upper-case character to lower-case.
    /// \param c    The character to convert.
    /// \return The lower-case version of c, or c if c is not upper-case.
    [[nodiscard]] static char to_lower(unsigned char c) noexcept
    {
        return (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c;
    }

    /// \brief  Determine if a character is alphabetic (A-Z, a-z).
    /// \param c    The character to check.
    /// \return \c true if c is aphabetic, \c false otherwise.
    [[nodiscard]] static bool is_alpha(unsigned char c) noexcept
    {
        return has_char_props(c, ALPHA);
    }

    /// \brief  Determine if a character is alphanumeric (A-Z, a-z, 0-9)
    /// \param c    The character to check.
    /// \return \c true if c is alphanumeric, \c false otherwise.
    [[nodiscard]] static bool is_alnum(unsigned char c) noexcept
    {
        return has_char_props(c, ALPHA | DIGIT);
    }

    /// \brief  Determine if a character is a decimal digit (0-9).
    /// \param c    The character to check.
    /// \return \c true if c is a decimal digit, \c false otherwise.
    [[nodiscard]] static bool is_digit(unsigned char c) noexcept
    {
        return has_char_props(c, DIGIT);
    }

    /// \brief  Determine if a character is a hexadecimal digit (0-9, A-F, a-f).
    /// \param c    The character to check.
    /// \return \c true if c is a hexadecimal digit, \c false otherwise.
    [[nodiscard]] static bool is_xdigit(unsigned char c) noexcept
    {
        return has_char_props(c, XDIGIT);
    }

    /// \brief  Determine if a character is a white-space character.
    ///         White-space characters include horizontal tab, line-feed,
    ///         vertical tab, form-feed, carriage-return and space.
    /// \param c    The character to check.
    /// \return \c true if c is a white-space character, \c false otherwise.
    [[nodiscard]] static bool is_white(unsigned char c) noexcept
    {
        return has_char_props(c, WHITE);
    }

    /// \brief  Determine if a character is a space (' ').
    /// \param c    The character to check.
    /// \return \c true if c is a space, \c false otherwise.
    [[nodiscard]] static bool is_space(unsigned char c) noexcept
    {
        return has_char_props(c, SPACE);
    }

    /// \brief  Determine if a character is in the URI unreserved set.
    /// \param c    The character to check.
    /// \return \c true if c is a URI unreserved character, \c false otherwise.
    [[nodiscard]] static bool is_unreserved(unsigned char c) noexcept
    {
        return has_char_props(c, UNRESERVED);
    }

    /// \brief  Determine if a character is a generic URI component delimiter.
    /// \param c    The character to check.
    /// \return \c true if c is a generic URI component delimiter,
    ///         \c false otherwise.
    [[nodiscard]] static bool is_gen_delim(unsigned char c) noexcept
    {
        return has_char_props(c, GEN_DELIM);
    }

    /// \brief  Determine if a character is a URI sub-component delimiter.
    /// \param c    The character to check
    /// \return \c true if c is a URI sub-component delimiter, \c false otherwise
    [[nodiscard]] static bool is_sub_delim(unsigned char c) noexcept
    {
        return has_char_props(c, SUB_DELIM);
    }

    /// \brief  Determine if a character is a URI reserved character.
    /// \param c    The character to check.
    /// \return \c true if c is a URI reserved character, \c false otherwise
    [[nodiscard]] static bool is_reserved(unsigned char c) noexcept
    {
        return is_gen_delim(c) || is_sub_delim(c);
    }

    /// \brief  Determine if a character is a URI pchar.
    /// \param c    The character to check
    /// \return \c true if c is a URI pchar, \c false otherwise.
    [[nodiscard]] static bool is_pchar(unsigned char c) noexcept
    {
        return is_unreserved(c) || is_sub_delim(c) || c == ':' || c == '@';
    }

    /// \brief  Determine if a character is a valid URI scheme character.
    /// \param c    The character to check.
    /// \return \c true if c is a valid URI scheme character, \c false otherwise.
    [[nodiscard]] static bool is_scheme_character(unsigned char c) noexcept
    {
        return has_char_props(c, SCHEME);
    }

    /// \brief  Determine if a character is a valid URI user information character.
    /// \param c    The character to check.
    /// \return \c true if c is a valid URI user information character, \c false otherwise.
    [[nodiscard]] static bool is_user_info_character(unsigned char c) noexcept
    {
        return has_char_props(c, USER_INFO);
    }

    /// \brief  Determine if a character is a valid URI authority character.
    /// \param c    The character to check.
    /// \return \c true if c is a valid URI authority character, \c false otherwise.
    [[nodiscard]] static bool is_authority_character(unsigned char c) noexcept
    {
        return has_char_props(c, AUTHORITY);
    }

    /// \brief  Determine if a character is a valid URI path character.
    /// \param c    The character to check.
    /// \return \c true if c is a valid URI path character, \c false otherwise.
    [[nodiscard]] static bool is_path_character(unsigned char c) noexcept
    {
        return has_char_props(c, PATH);
    }

    /// \brief  Determine if a character is a valid URI query character.
    /// \param c    The character to check.
    /// \return \c true if c is a valid URI query character, \c false otherwise.
    [[nodiscard]] static bool is_query_character(unsigned char c) noexcept
    {
        return has_char_props(c, QUERY);
    }

    /// \brief  Determine if a character is a valid URI fragment character.
    /// \param c    The character to check.
    /// \return \c true if c is a valid URI fragment character, \c false otherwise.
    [[nodiscard]] static bool is_fragment_character(unsigned char c) noexcept
    {
        return has_char_props(c, FRAGMENT);
    }

    /// \brief  Convert a string to lower case in-place.
    /// @param str String to convert.
    static void lower(std::string &str)
    {
        std::transform(str.begin(), str.end(), str.begin(),
                        [](unsigned char ch) { return to_lower(ch); });
    }

    /// \brief  Convert a hexadecimal digit character to its decimal value.
    /// \param hdigit   A character representing a hexadecimal digit.
    /// \return The decimal value of the hexadecimal dight.
    /// \exception brace::UriError if hdigit is not a valid hexadecimal digit.
    [[nodiscard]] static char hex_digit_to_decimal(unsigned char hdigit)
    {
        char    rv{0};

        if (hdigit >= '0' && hdigit <= '9')
            rv = hdigit - '0';
        else if (hdigit >= 'A' && hdigit <= 'F')
            rv = 10 + (hdigit - 'A');
        else if (hdigit >= 'a' && hdigit <= 'f')
            rv = 10 + (hdigit - 'a');
        else
            throw UriError("Invalid hex digit");

        return rv;
    }

    /// \brief  Convert two hexadecimal digits to a decimal value.
    /// \param hi   The hexadecimal digit representing the high-order nibble.
    /// \param lo   The hexadecimal digit representing the low-order nibble.
    /// \return The decimal value of the combined hexadecimal digits.
    /// \exception brace::UriError if hi or lo are invalid hexadecimal digits.
    [[nodiscard]] static char decode(unsigned char hi, unsigned char lo)
    {
        return (hex_digit_to_decimal(hi) << 4) | hex_digit_to_decimal(lo);
    }

    /// \brief  Convert a string in the form "%XX" to a decimal value,
    //          where "X" is a hexadecimal digit.
    /// \param str  Pct-encoded string to convert.
    /// \return The decimal value of the combined hexadecimal digits.
    /// \exception  brace::UriError if str is malformed.
    [[nodiscard]] static char decode_pct(std::string_view str)
    {
        if (str.size() != 3 || str[0] != '%')
            throw UriError("Invalid pct-encoding triplet");

        return decode(str[1], str[2]);
    }

    /// \brief  Decode a pct-encoded string.
    /// \param str          The pct-encoded string to be decoded.
    /// \param needs_decode A function that is called to determine whether a given
    ///                     character should be decoded.
    /// \return A string made up of the decoded content of str.
    /// \exception  brace::UriError if an error is encountered during decoding.
    [[nodiscard]] static std::string decode(std::string_view str, std::function<bool(unsigned char ch)> needs_decode)
    {
        std::string rv;

        for (auto it{str.cbegin()}; it != str.cend(); ++it)
        {
            if (*it == '%')
            {
                if (   it + 1 != str.cend() && it + 2 != str.cend()
                    && is_xdigit(*(it + 1)) && is_xdigit(*(it + 2)))
                {
                    auto    ch{decode(*(it + 1), *(it + 2))};

                    if (needs_decode(ch))
                    {
                        rv.push_back(ch);
                        it += 2;
                    }
                    else
                    {
                        rv.push_back(*it);
                    }
                }
                else
                {
                    throw UriError("'%' must be followed by two hex digits");
                }
            }
            else
            {
                rv.push_back(*it);
            }
        }

        return rv;
    }

    /// \brief  Decode pct-encoded characters in the "unreserved" set
    ///         (letters, digits, '-', '.', '_', '~').
    /// \param str  The string to be decoded.
    /// \return A new string containing the decoded result.
    /// \exception  brace::UriError if an error is encountered during decoding.
    /// \details    The main purpose of this function is to decode
    ///             characters that almost certainly should not have
    ///             been encoded in the first place.
    ///             See https://datatracker.ietf.org/doc/html/rfc3986#section-6.2.2.2
    [[nodiscard]] static std::string decode_unreserved(std::string_view str)
    {
        return decode(str, [](unsigned char ch){ return is_unreserved(ch); });
    }

    /// \brief  Convert any pct-encoding triplets to upper-case, such as %7b => %7B.
    ///         The conversion is done in-place.
    ///         See https://datatracker.ietf.org/doc/html/rfc3986#section-6.2.2.1
    /// \param str  String to be converted.
    /// \return The number of pct-encoding triplets found. Not just those converted.
    /// \exception  brace::UriError on malformed triplet.
    static size_t case_normalize_pct_triplets(std::string &str)
    {
        size_t  count{0};

        for (auto it{str.begin()}; it != str.end(); ++it)
        {
            if (*it == '%')
            {
                if (   it + 1 != str.end() && it + 2 != str.end()
                    && is_xdigit(*(it + 1)) && is_xdigit(*(it + 2)))
                {
                    ++count;

                    ++it;   // step over the '%'

                    *it = to_upper(*it);
                    ++it;
                    *it = to_upper(*it);
                }
                else
                {
                    throw UriError("'%' must be followed by two hex digits");
                }
            }
        }

        return count;
    }

    /// \brief  Get the default port for certain well-known schemes.
    /// \param scheme   The scheme name.
    /// \return The default port number associated with the given scheme,
    ///         or -1 if the scheme is not recognized.
    [[nodiscard]] static int default_port(std::string_view scheme) noexcept
    {
        if (scheme == "ftp")
            return 21;
        else if (scheme == "ssh")
            return 22;
        else if (scheme == "telnet")
            return 23;
        else if (scheme == "gopher")
            return 70;
        else if (scheme == "http" || scheme == "ws")
            return 80;
        else if (scheme == "nntp")
            return 119;
        else if (scheme == "imap")
            return 143;
        else if (scheme == "ldap")
            return 389;
        else if (scheme == "https" || scheme == "wss")
            return 443;
        else if (scheme == "rtsp")
            return 554;
        else if (scheme == "sip")
            return 5060;
        else if (scheme == "sips")
            return 5061;
        else if (scheme == "xmpp")
            return 5222;
        else
            return -port_default;
    }

    [[nodiscard]] static std::string encode(std::string_view unencoded, std::function<bool(unsigned char)> needs_encode)
    {
        static const char * const hex_digits{"0123456789ABCDEF"};

        std::string rv;

        for (auto &ch : unencoded)
        {
            if (needs_encode(ch))
            {
                rv.push_back('%');
                rv.push_back(hex_digits[(ch >> 4) & 0x0F]);
                rv.push_back(hex_digits[ch & 0x0F]);
            }
            else
            {
                rv.push_back(ch);
            }
        }

        return rv;
    }

public:
    /// \brief  Percent-encode a data string. All characters except those in the
    ///         URI unreserved set (letter, digit, '-', '.', '_', '~') will be encoded.
    /// \param unencoded    An unencoded string to be encoded.
    /// \return A new string containing pct-encoded data.
    [[nodiscard]] static std::string encode_data(std::string_view unencoded)
    {
        return encode(unencoded, [](unsigned char c) { return !is_unreserved(c); });
    }
    /// \brief  Percent-encode user information. All characters except valid user
    ///         information characters, including the percent sign ('%'), will be encoded.
    /// \param unencoded    An unencoded string to be encoded.
    /// \return A new string containing pct-encoded data.
    [[nodiscard]] static std::string encode_user_info(std::string_view unencoded)
    {
        return encode(unencoded, [](unsigned char c) { return !is_user_info_character(c) || c == '%'; });
    }
    /// \brief  Percent-encode a URI host. A host generally should not be encoded
    ///         unless it contains characters outside the ASCII range. Only those
    ///         characters outside the printable ASCII range will be encoded.
    ///         In particular, the percent sign ('%') is not encoded.
    /// \param unencoded    An unencoded string to be encoded.
    /// \return A new string containing pct-encoded data.
    [[nodiscard]] static std::string encode_host(std::string_view unencoded)
    {
        return encode(unencoded, [](unsigned char c) { return c > 127 || c <= ' '; });
    }
    /// \brief  Percent-encode a URI path. All characters except valid path characters,
    ///         including the percent sign ('%'), will be encoded.
    /// \param unencoded    An unencoded string to be encoded.
    /// \return A new string containing pct-encoded data.
    [[nodiscard]] static std::string encode_path(std::string_view unencoded)
    {
        return encode(unencoded, [](unsigned char c) { return !is_path_character(c) || c == '%'; });
    }
    /// \brief  Percent-encode a URI query. All characters except valid query characters,
    ///         including the percent sign ('%'), will be encoded.
    /// \param unencoded    An unencoded string to be encoded.
    /// \return A new string containing pct-encoded data.
    [[nodiscard]] static std::string encode_query(std::string_view unencoded)
    {
        return encode(unencoded, [](unsigned char c) { return !is_query_character(c) || c == '%'; });
    }
    /// \brief  Percent-encode a URI fragment. All characters except valid fragment characters,
    ///         including the percent sign ('%'), will be encoded.
    /// \param unencoded    An unencoded string to be encoded.
    /// \return A new string containing pct-encoded data.
    [[nodiscard]] static std::string encode_fragment(std::string_view unencoded)
    {
        return encode(unencoded, [](unsigned char c) { return !is_fragment_character(c) || c == '%'; });
    }
    /// \brief  Percent-encode a full URI. All characters except those in the URI
    ///         unreserved set (letter, digit, '-', '.', '_', '~') and in the URI
    ///         reserved set (':', '/', '?', '#', '[', ']', '@', '!', '$', '&', ''',
    ///         '(', ')', '*', '+', ',', ';', '=') will be encoded.
    /// \param unencoded    An unencoded string to be encoded.
    /// \return A new string containing pct-encoded data.
    [[nodiscard]] static std::string encode_uri(std::string_view unencoded)
    {
        return encode(unencoded, [](unsigned char c) { return !is_unreserved(c) && !is_reserved(c); });
    }

    /// \brief  Decode a pct-encoded string. All pct-encoded characters are decoded.
    /// \param str  The string to be decoded
    /// \return A new string containing the decoded result.
    /// \exception  brace::UriError if an error is encountered during decoding.
    [[nodiscard]] static std::string decode(std::string_view str)
    {
        return decode(str, [](unsigned char ch) { return true; });
    }

public:
    /// \brief  Construct an empty Uri object.
    Uri()
      : Uri{"/"}
    {}

    /// \brief  Construct a new Uri object from an encoded URI string
    /// \param encoded_str  An encoded URI string.
    /// \exception  brace::UriError if parsing or normalization fails.
    explicit Uri(std::string_view encoded_str)
      : _port{-port_default}
    {
        parse(encoded_str);
        normalize();
    }

    /// \brief  Copy constructor
    /// \param other    Another Uri from which to copy.
    Uri(const Uri &other) = default;
    /// \brief  Move constructor
    /// \param other    Another Uri from which to move.
    Uri(Uri &&other) noexcept = default;
    /// \brief  Copy assignment operator
    /// \param rhs  Uri object from which to copy
    /// \return *this
    Uri &operator=(const Uri &rhs) = default;
    /// \brief  Move assignment operator
    /// \param rhs  Uri object from which to move.
    /// \return *this
    Uri &operator=(Uri &&rhs) noexcept = default;

    /// \brief  Swap the contents of this Uri with another.
    /// \param other    Other Uri with which to swap.
    void swap(Uri &other) noexcept
    {
        std::swap(_port, other._port);
        std::swap(_scheme, other._scheme);
        std::swap(_user_info, other._user_info);
        std::swap(_host, other._host);
        std::swap(_path, other._path);
        std::swap(_query, other._query);
        std::swap(_fragment, other._fragment);
        std::swap(_uri_str, other._uri_str);
    }

    Uri &operator=(const std::string_view encoded_str)
    {
        clear();
        parse(encoded_str);
        normalize();
        return *this;
    }

    /// \brief  Return the full encoded Uri as a string.
    /// \return A string containing the full encoded URI.
    [[nodiscard]] std::string str() const
    {
        // String the pieces together
        std::string rv;
        if (!_scheme.empty())
            rv.append(_scheme).push_back(':');

        if (!_host.empty())
        {
            rv.append("//");

            if (!_user_info.empty())
                rv.append(_user_info).push_back('@');

            rv.append(_host);

            // Don't include :<port> if we know the port is the default for our scheme.
            // See https://datatracker.ietf.org/doc/html/rfc3986#section-6.2.3
            if (_port > -port_default && default_port(_scheme) != _port)
            {
                rv.push_back(':');
                rv.append(std::to_string(_port));
            }
        }

        if (!_path.empty())
        {
            if (!_host.empty() && _path[0] != '/')
                rv.push_back('/');

            rv.append(_path);
        }

        if (!_query.empty())
        {
            rv.push_back('?');
            rv.append(_query);
        }

        if (!_fragment.empty())
        {
            rv.push_back('#');
            rv.append(_fragment);
        }

        return rv;
    }

    /// \brief  Return the scheme component as a string.
    /// \return A string containing the scheme component.
    [[nodiscard]] std::string scheme() const
    {
        return _scheme;
    }
    /// \brief  Set the scheme component of the Uri.
    /// \param str The new scheme
    void scheme(std::string_view str)
    {
        if (!str.empty() && is_alpha(str[0]))
            throw UriError("Scheme must begin with a letter");

        for (char c : str)
            if (!is_scheme_character(c))
                throw UriError("Invalid character in scheme");

        _scheme = str;
        lower(_scheme);
    }

    /// \brief  Return the user information component as a string.
    /// \return A string containing the user information component.
    [[nodiscard]] std::string user_info() const
    {
        return _user_info;
    }
    /// \brief  Set the user information component of the Uri.
    /// \param str The new user information component
    void user_info(std::string_view str)
    {
        std::string s{str};

        case_normalize_pct_triplets(s);

        for (size_t ndx{0}; ndx < s.size(); ++ndx)
        {
            if (s[ndx] == '%')
                ndx += 2;   // we've already validated pct-encoding triplets
            else if (!is_user_info_character(s[ndx]))
                throw UriError("Invalid user-info string");
        }

        _user_info = s;
    }

    /// \brief  Return the user name from the user information component as a string.
    /// \return A string containing the user name.
    [[nodiscard]] std::string username() const
    {
        auto    pos{_user_info.find(':')};

        if (pos != std::string::npos)
            return _user_info.substr(0, pos);

        return _user_info;
    }

    /// \brief  Return the password from the user information component as a string.
    /// \return A string containing the password.
    [[nodiscard]] std::string password() const
    {
        auto    pos{_user_info.find(':')};

        if (pos != std::string::npos)
            return _user_info.substr(pos + 1);

        return {};
    }

    /// \brief  Return the host component as a string.
    /// \return A string containing the host component.
    [[nodiscard]] const std::string host() const
    {
        return _host;
    }
    /// \brief  Set the new host into the Uri.
    /// \param host The new host
    void host(std::string_view host)
    {
        std::string s{host};

        case_normalize_pct_triplets(s);

        //TODO: Validate the host string.
        //      This involves identifying IPv4 and IPV6 addresses
        //      as well as 'regname' strings, defined as
        //          reg-name = *( unreserved / pct-encoded / sub-delims )
        _host = s;
    }

    /// \brief  Return the port value as an integer.
    /// \return The specified port, or -1 if no port was specified.
    [[nodiscard]] int port() const noexcept
    {
        if (_port == -port_default)
            return default_port(_scheme);
        return _port;
    }
    /// \brief  Set a new port number into the Uri.
    /// \param port_num The new port number.
    ///
    /// \remark Setting the port to a negative value will use the default
    /// port number for the scheme, if known.
    void port(int port_num) noexcept
    {
        _port = port_num < 0 ? port_default : port_num;
    }

    /// \brief  Return the authority component as a string.
    /// \return A string containing the authority component.
    [[nodiscard]] std::string authority() const
    {
        std::string rv;

        if (!_user_info.empty())
        {
            rv.append(_user_info);
            rv.push_back('@');
        }

        // if the host looks like an IPv6 (or higher) address,
        // wrap it in square brackets
        if (_host.find(':') != std::string::npos)
        {
            rv.push_back('[');
            rv.append(_host);
            rv.push_back(']');
        }
        else
        {
            rv.append(_host);
        }

        // Don't include :<port> if we know the port is the default for our scheme.
        // See https://datatracker.ietf.org/doc/html/rfc3986#section-6.2.3
        if (_port > -port_default && default_port(_scheme) != _port)
        {
            rv.push_back(':');
            rv.append(std::to_string(_port));
        }

        return rv;
    }

    /// \brief  Return the path component as a string.
    /// \return A string containing the path component.
    [[nodiscard]] std::string path() const
    {
        return _path;
    }

    /// \brief  Return the query component as a string.
    /// \return A string containing the query component.
    [[nodiscard]] std::string query() const
    {
        return _query;
    }

    /// \brief  Return the fragment component as a string.
    /// \return A string containing the fragment component.
    [[nodiscard]] std::string fragment() const
    {
        return _fragment;
    }

    /// \brief  Determine whether the Uri is empty.
    /// \return \c true if the Uri is empty, \c false otherwise.
    [[nodiscard]] bool is_empty() const noexcept
    {
#if 1
        return  _scheme.empty()
            &&  _user_info.empty()
            &&  _host.empty()
            &&  (_path.empty() || _path == "/")
            &&  _query.empty()
            &&  _fragment.empty();
#else
        return _uri_str.empty() || _uri_str == "/";
#endif
    }

    /// \brief  Clear the contents of this Uri.
    void clear()
    {
        _port = port_default;
        _scheme.clear();
        _user_info.clear();
        _host.clear();
        _path.clear();
        _query.clear();
        _fragment.clear();
        _uri_str.clear();   //TODO: Temporary!!!

    }

    /// \brief  Determine if another Uri object is equal to this one.
    /// \param other    Another Uri object to compare against.
    /// \return \c true if the other Uri is equal to this one, \c false otherwise.
    [[nodiscard]] bool operator==(const Uri &other) const
    {
        if (is_empty() && other.is_empty())
            return true;
        if (is_empty() || !other.is_empty())
            return false;
        if (scheme() != other.scheme())
            return false;
        if (decode(user_info()) != decode(other.user_info()))
            return false;
        if (decode(host()) != decode(other.host()))
            return false;
        if (port() != other.port())
            return false;
        if (decode(path()) != decode(other.path()))
            return false;
        if (decode(query()) != decode(other.query()))
            return false;
        if (decode(fragment()) != decode(other.fragment()))
            return false;

        return true;
    }

    /// \brief  Determine if another Uri object is not equal to this one
    /// \param other    Another Uri object to compare against.
    /// \return \c true if the other Uri is not equal to this one, \c false otherwise.
    [[nodiscard]] bool operator !=(const Uri &other) const
    {
        return !operator==(other);
    }

    /// \brief  Determine if another Uri object is lexically less than this one.
    /// \param other    Another Uri object to compare against.
    /// \return \c true if this Uri object is less than other.
    [[nodiscard]] bool operator <(const Uri &other) const
    {
        return _uri_str < other._uri_str;
    }


    [[nodiscard]] static std::vector<std::pair<std::string, std::string>> query_items(std::string_view query, bool plus_is_space)
    {
        std::vector<std::pair<std::string, std::string>>    rv{};
        size_t  last_amp_ndx{0};

        while (last_amp_ndx != std::string_view::npos)
        {
            auto    amp_ndx{query.find('&', last_amp_ndx)};
            if (amp_ndx == std::string_view::npos)
                amp_ndx = query.find(';', last_amp_ndx);

            auto    kv_pair{query.substr(last_amp_ndx,
                                         amp_ndx == std::string_view::npos
                                            ? query.size() - last_amp_ndx
                                            : amp_ndx - last_amp_ndx)
                           };
            last_amp_ndx = amp_ndx == std::string_view::npos
                                ? std::string_view::npos
                                : amp_ndx + 1;

            std::string_view    key{};
            std::string_view    value{};
            auto        eq_ndx{kv_pair.find('=')};
            if (eq_ndx == std::string_view::npos)
            {
                // no equal sign found. Treat value as empty
                key = kv_pair;
            }
            else if (eq_ndx == 0)
            {
                // Equal sign found a first character of query. Associate value with empty key
                auto    beg{kv_pair.begin() + eq_ndx + 1};
                value = {beg, static_cast<size_t>(std::distance(beg, kv_pair.end()))};
            }
            else
            {
                // Normal key/value pair.
                key = {kv_pair.begin(), eq_ndx};
                auto    beg{kv_pair.begin() + eq_ndx + 1};
                value = {beg, static_cast<size_t>(std::distance(beg, kv_pair.end()))};
            }

            std::string k{};
            std::string v{};
            if (plus_is_space)
            {
                for (auto ch : key)
                {
                    if (ch == '+')
                        k.push_back(' ');
                    else
                        k.push_back(ch);
                }
                for (auto ch : value)
                {
                    if (ch == '+')
                        v.push_back(' ');
                    else
                        v.push_back(ch);
                }
            }
            else
            {
                k = key;
                v = value;
            }

            k = decode(k);
            v = decode(v);
            rv.push_back(std::make_pair(k, v));
        }

        return rv;
    }
    [[nodiscard]] std::vector<std::pair<std::string, std::string>> query_items(bool plus_is_space) const
    {
        if (!_query.empty())
            return query_items(_query, plus_is_space);

        return {};
    }

    /// \brief  Return a map of query key/value pairs specified in the given string.
    /// \param query    A string containing the query portion of a URI.
    /// \return A std::map of query name/value pairs.
    [[nodiscard]] static std::map<std::string, std::string> map_queries(std::string_view query)
    {
    //TODO: Replace this function with one that returns a vector of pairs
    //      of strings:
    //          std::vector<std::pair<std::string, std::string>>
    //      This is to allow duplicate keys
        std::map<std::string, std::string>  rv;
        size_t  last_amp_ndx{0};

        while (last_amp_ndx != std::string_view::npos)
        {
            auto    amp_ndx{query.find('&', last_amp_ndx)};
            if (amp_ndx == std::string_view::npos)
                amp_ndx = query.find(';', last_amp_ndx);

            auto    kv_pair{query.substr(last_amp_ndx,
                                         amp_ndx == std::string_view::npos
                                            ? query.size() - last_amp_ndx
                                            : amp_ndx - last_amp_ndx)
                    };
            last_amp_ndx = amp_ndx == std::string_view::npos
                                ? std::string_view::npos
                                : amp_ndx + 1;

            auto    eq_ndx{kv_pair.find('=')};
            if (eq_ndx == std::string_view::npos)
            {
                // No equal sign found. Not a valid key/value pair
                continue;
            }
            else if (eq_ndx == 0)
            {
                // Equal sign found at first character of query. Associate value with empty key
                auto                beg{kv_pair.begin() + eq_ndx + 1};
                std::string_view    value{beg, static_cast<size_t>(std::distance(beg, kv_pair.end()))};
                rv[{}] = value;
            }
            else
            {
                // Normal key/value pair.
                std::string_view    key{kv_pair.begin(), eq_ndx};
                auto                beg{kv_pair.begin() + eq_ndx + 1};
                std::string_view    value{beg, static_cast<size_t>(std::distance(beg, kv_pair.end()))};

                rv[std::string{key}] = value;
            }
        }

        return rv;
    }
    /// \brief  Return a map of query key/value pairs from the URI.
    /// \return A std::map of query name/value pairs.
    [[nodiscard]] std::map<std::string, std::string> map_queries() const
    {
        if (!query().empty())
            return map_queries(query());

        return {};
    }

    /// \brief  Return a vector of path segments found in the given string.
    /// \param path A string containing the path portion of a URI.
    /// \return An std::vector of path segment strings.
    [[nodiscard]] static std::vector<std::string> path_segments(const std::string &path)
    {
        std::vector<std::string>    rv;
        std::stringstream           ss{path};
        std::string                 s;

        ss.imbue(std::locale::classic());

        while (std::getline(ss, s, '/'))
            if (!s.empty())
                rv.push_back(s);

        return rv;
    }
    /// \brief  Return a vector of path segments found in the path component of the URI.
    /// \return An std::vector of path segment strings.
    [[nodiscard]] std::vector<std::string> path_segments() const
    {
        if (!path().empty())
            return path_segments(path());

        return {};
    }

protected:
    /// \brief  Parse an encoded string into a Uri's components.
    /// \param str  The encoded string to be parsed.
    /// \exception  brace::UriError if an error is encountered during parsing.
    void parse(std::string_view str)
    {
        if (!str.empty())
        {
            auto    it{str.cbegin()};
            auto    end{str.cend()};
            bool    use_scheme_default_port{false};
            bool    is_rel_ref{true};

            // search for a colon that appears *before* a slash
            for (auto it2{it}; *it2 != '/' && it2 != end; ++it2)
            {
                if (*it2 == ':')
                {
                    // found it. looks like we have a scheme
                    is_rel_ref = false;
                    break;
                }
            }

            auto    scheme_begin{end};
            auto    scheme_end{end};
            if (!is_rel_ref)
            {
                if (!is_alpha(*it))
                    throw UriError("Scheme must begin with a letter");

                scheme_begin = it++;
                for (; *it != ':'; ++it)
                    if (!is_scheme_character(*it))
                        throw UriError("Invalid character in scheme");
                scheme_end = it;

                // step over the colon
                ++it;
            }

            auto    auth_begin{end};
            auto    auth_end{end};
            auto    username_begin{end};
            auto    username_end{end};
            auto    password_begin{end};
            auto    password_end{end};
            auto    host_begin{end};
            auto    host_end{end};
            int     port{port_default};
            auto    user_info_begin{end};
            auto    user_info_end{end};
            // if we next encounter two slashes, we've found the authority section.
            // we parse out that section, getting any user information, host, and port
            // portions.
            if (it != end && it + 1 != end && *it == '/' && *(it+1) == '/')
            {
                it += 2;

                auth_begin = it;
                for (; it != end && *it != '/' && *it != '?' && *it != '#'; ++it)
                    if (!is_authority_character(*it))
                        throw UriError("Invalid character in authority");

                auth_end = it;

                if (auth_begin != auth_end)
                {
                    auto    port_begin{auth_end - 1};

                    // scan backward from the end of the authority area. The port, if present,
                    // is at the end of the authority area, delimited by a colon (':'). The
                    // port is made up of digits only.
                    for (; is_digit(*port_begin) && port_begin != auth_begin; --port_begin)
                        ;

                    if (*port_begin == ':')
                    {
                        host_begin = auth_begin;
                        host_end = port_begin;

                        // step over the colon
                        ++port_begin;

                        if (port_begin == auth_end)
                        {
                            // Colon was given, but no port number
                            use_scheme_default_port = true;
                        }
                        else
                        {
                            auto [p, ec] = std::from_chars(port_begin, auth_end, port);
                            if (ec == std::errc::result_out_of_range)
                                throw UriError("Port number is too large");
                            if (ec == std::errc::invalid_argument)
                                throw UriError("Invalid port value");
                        }
                    }
                    else
                    {
                        // didn't find port
                        use_scheme_default_port = true;
                        host_begin = auth_begin;
                        host_end = auth_end;
                    }

                    // check for user information
                    // User information, if present, precedes the host component and
                    // is delimited by an '@' symbol.
                    auto    ui_end{host_begin};

                    for (; is_user_info_character(*ui_end) && ui_end != host_end; ++ui_end)
                        ;

                    if (*ui_end == '@')
                    {
                        host_begin = ui_end + 1;
                        user_info_begin = auth_begin;
                        user_info_end = ui_end;

                        username_begin = user_info_begin;
                        auto it_colon{std::find(user_info_begin, user_info_end, ':')};
                        if (it_colon != user_info_end)
                        {
                            username_end = it_colon;
                            password_begin = it_colon + 1;
                            password_end = user_info_end;
                        }
                        else
                        {
                            username_end = user_info_end;
                        }
                    }
                }
            } // end of Authority section

            auto    path_begin{end};
            auto    path_end{end};
            if (it != end && (*it == '/' || is_path_character(*it)))
            {
                path_begin = it;

                for (; it != end && *it != '?' && *it != '#'; ++it)
                    if (!is_path_character(*it))
                        throw UriError("Invalid character in path");

                path_end = it;
            }

            auto    query_begin{end};
            auto    query_end{end};
            if (it != end && *it == '?')    // found a '?', must be a query
            {
                // step over the '?'
                ++it;
                query_begin = it;

                for (; it != end && *it != '#'; ++it)
                    if (!is_query_character(*it))
                        throw UriError("Invalid character in query");

                query_end = it;
            }

            auto    fragment_begin{end};
            auto    fragment_end{end};
            if (it != end && *it == '#')    // found a '#', must be a fragment
            {
                // step over the '#'
                ++it;
                fragment_begin = it;

                for (; it != end; ++it)
                    if (!is_fragment_character(*it))
                        throw UriError("Invalid character in fragment");
            }

            if (scheme_begin != end)
            {
                // The scheme has already been validated.
                // There are no encoding issues because the scheme
                // is not permitted to contain pct-encoding chars
                _scheme.assign(scheme_begin, scheme_end);
                // lower-case the scheme string in-place
                //std::transform(_scheme.begin(), _scheme.end(), _scheme.begin(),
                //                [](unsigned char ch) { return to_lower(ch); });
                lower(_scheme);
            }

            if (user_info_begin != end)
                _user_info.assign(user_info_begin, user_info_end);
            else
                _user_info.clear();

            if (host_begin != end)
            {
                _host.clear();
                if (*host_begin == '[')
                {
                    auto    it = host_begin + 1;

                    while (it != end && *it != ']')
                        _host.push_back(*it++);

                    if (it == end)
                        throw UriError("non-terminated IPv6 address");
                    if (++it != host_end)
                        throw UriError("characters follow end of IPv6 address");
                }
                else
                {
                    _host.assign(host_begin, host_end);
                }
            }
            else
            {
                _host.clear();
            }
            if (path_begin != end)
                _path.assign(path_begin, path_end);
            else
            //    _path.assign("/");
                _path.clear();
            if (query_begin != end)
                _query.assign(query_begin, query_end);
            else
                _query.clear();
            if (fragment_begin != end)
                _fragment.assign(fragment_begin, fragment_end);
            else
                _fragment.clear();
            if (use_scheme_default_port)
                _port = default_port(_scheme);
            else
                _port = port;
        }
        else
        {
            clear();
        }
    }

private:
    /// \brief  Perform normalizations.
    ///         See https://datatracker.ietf.org/doc/html/rfc3986#section-6.2.2
    /// \exception  brace::UriError if an error is encountered.
    void normalize()
    {
        // Nothing to do for scheme. It was validated and lower-cased in parse.

        // User Info
        if (case_normalize_pct_triplets(_user_info))
            _user_info = decode_unreserved(_user_info);

        // Host
        auto    pos{std::string::npos};
        if (case_normalize_pct_triplets(_host))
        {
            // We found at least one pct-encoding triplet.
            // Decode any triplets that shouldn't not have been encoded.
            _host = decode_unreserved(_host);

            pos = _host.find('%');
            if (pos != std::string::npos)
            {
                // There are still some encoded values, so we'll lower-case
                // the host name more carefully, avoiding pct-encoded triplets.
                for (auto it{_host.begin()}; it != _host.end(); ++it)
                {
                    if (*it == '%')
                        it += 2;    // step over the triplet (we already know it's valid)
                    else
                        *it = to_lower(*it);
                }
            }
        }
        if (pos == std::string::npos)
        {
            // There are no pct-encoding triplets, so we can just lower-case
            // the host in-place
            lower(_host);

        }

        // Path
        if (case_normalize_pct_triplets(_path))
            _path = decode_unreserved(_path);

//        if (!_host.empty() && _path.empty())
//            _path = "/";
//        else if (!_host.empty() && _path[0] != '/')
//            _path.insert(_path.begin(), 1, '/');

        // Query
        if (case_normalize_pct_triplets(_query))
            _query = decode_unreserved(_query);

        // Fragment
        if (case_normalize_pct_triplets(_fragment))
            _fragment = decode_unreserved(_fragment);
    }

    /// \brief  Merge base and relative paths as outlined in RFC 3986, section 5.2.3
    ///         (https://datatracker.ietf.org/doc/html/rfc3986#section-5.2.3)
    /// \param relative The relative URI path
    /// \return A string containing the merged paths
    [[nodiscard]] std::string merge_paths(std::string &relative) const
    {
        if ((!user_info().empty() || !host().empty()) && path().empty())
        {
            return '/' + relative;
        }
        else
        {
            const auto &base_path{path()};
            auto        end_slash = base_path.rfind('/');

            if (end_slash == std::string::npos)
                return relative;
            else
                return base_path.substr(0, end_slash + 1) + relative;
        }
    }

    /// \brief  Remove redundant dot-segments from a URI path.
    ///         See RFC3986, section 5.2.4
    ///         (https://datatracker.ietf.org/doc/html/rfc3986#section-5.2.4)
    /// \param path URI path.
    /// \return A new path string with redundant dot-segments removed.
    [[nodiscard]] static std::string remove_dot_segments(const std::string &path)
    {
        static const std::string    dot_segment{"."};
        static const std::string    dotdot_segment{".."};

        if (path.find('.') == std::string::npos)
            return path;

        std::vector<std::string>    segs;
        const auto segments = path_segments(path);

        for (auto &segment : segments)
        {
            if (segment == dot_segment)
                continue;
            else if (segment != dotdot_segment)
                segs.push_back(segment);
            else if (!segs.empty())
                segs.pop_back();
        }

        std::string     rv;
        if (!segs.empty())
        {
            rv = segs[0];
            for (size_t i=1; i != segs.size(); ++i)
            {
                rv.push_back('/');
                rv.append(segs[i]);
            }

            if (segments.back() == dot_segment || segments.back() == dotdot_segment || path.back() == '/')
                rv.push_back('/');
        }

        return rv;
    }

    /// \brief  Resolve a relative URI, using this one as base, as described in
    ///         RFC 3986, section 5 (https://datatracker.ietf.org/doc/html/rfc3986#section-5)
    /// \param relative     Relative URI string
    /// \return A string containing the resolved URI.
    [[nodiscard]] std::string resolve_relative_uri(const std::string &relative) const
    {
        if (relative.empty())
            return str();

        Uri r{relative};
        Uri t{};

        if (!r.scheme().empty())
        {
            t._scheme = r.scheme();
            t._user_info = r.user_info();
            //t._username = r.username();
            //t._password = r.password();
            t._host = r.host();
            t._path = remove_dot_segments(r.path());
            t._query = r.query();
        }
    }

private:
    int             _port;
    std::string     _scheme;
    //std::string     _authority;
    std::string     _user_info;
    //std::string     _username;
    //std::string     _password;
    std::string     _host;
    std::string     _path;
    std::string     _query;
    std::string     _fragment;
    std::string     _uri_str;
};

}

#endif  // BRACE_LIB_URI_INC

