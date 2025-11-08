#define CATCH_CONFIG_MAIN
#include "catch2/catch.hpp"

#include <string_view>

#include "brace/uri.h"

TEST_CASE("Simple URI parsing")
{
    REQUIRE(brace::Uri::decode("http:%2F%2F") == "http://");
    brace::Uri  ex{"eXAMPLE://a/./b/../b/%63/%7bfoo%7d"};

    // Test default constructor
    brace::Uri  defaultUri;
    REQUIRE(defaultUri.is_empty());
    REQUIRE(defaultUri.path() == "/");

    brace::Uri  emptyUri{""};
    REQUIRE(emptyUri.is_empty());


    brace::Uri  uri{"hTTPs://fREd.com"};
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "https");
    REQUIRE(uri.authority() == "fred.com");
    REQUIRE(uri.host() == "fred.com");
    REQUIRE(uri.port() == 443);
    REQUIRE(uri.str() == "https://fred.com");

    uri = "https://[2001:db8::7]:/file;p=1?q=2#third";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "https");
    REQUIRE(uri.authority() == "[2001:db8::7]");
    REQUIRE(uri.host() == "2001:db8::7");
    REQUIRE(uri.port() == 443);
    auto query_items(uri.query_items(false));
    REQUIRE(query_items.size() == 1);
    REQUIRE((query_items[0].first == "q" && query_items[0].second == "2"));
    REQUIRE(uri.fragment() == "third");

    uri = "https://bob:bobby@www.lunatech.com:8080/file;p=1?q=2#third";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "https");
    REQUIRE(uri.authority() == "bob:bobby@www.lunatech.com:8080");
    REQUIRE(uri.username() == "bob");
    REQUIRE(uri.password() == "bobby");
    REQUIRE(uri.host() == "www.lunatech.com");
    REQUIRE(uri.path() == "/file;p=1");
    auto segments = uri.path_segments();
    REQUIRE(segments.size() == 1);
    REQUIRE(segments[0] == "file;p=1");
    query_items = uri.query_items(true);
    REQUIRE(query_items.size() == 1);
    REQUIRE((query_items[0].first == "q" && query_items[0].second == "2"));
    REQUIRE(uri.fragment() == "third");

    uri = "https://c212.net/c/link/?t=0&l=en&o=3466342-1&h=1955860405&u=https%3A%2F%2Fwww.igt.com%2F&a=www.igt.com";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "https");
    REQUIRE(uri.authority() == "c212.net");
    REQUIRE(uri.host() == "c212.net");
    REQUIRE(uri.port() == 443);
    REQUIRE(uri.path() == "/c/link/");
    segments = uri.path_segments();
    REQUIRE(segments.size() == 2);
    REQUIRE(segments[0] == "c");
    REQUIRE(segments[1] == "link");
    REQUIRE(uri.query() == "t=0&l=en&o=3466342-1&h=1955860405&u=https%3A%2F%2Fwww.igt.com%2F&a=www.igt.com");
    query_items = uri.query_items(true);
    REQUIRE(query_items.size() == 6);
    REQUIRE((query_items[0].first == "t" && query_items[0].second == "0"));
    REQUIRE((query_items[1].first == "l" && query_items[1].second == "en"));
    REQUIRE((query_items[2].first == "o" && query_items[2].second == "3466342-1"));
    REQUIRE((query_items[3].first == "h" && query_items[3].second == "1955860405"));
    REQUIRE((query_items[4].first == "u" && query_items[4].second == "https://www.igt.com/"));
    REQUIRE((query_items[5].first == "a" && query_items[5].second == "www.igt.com"));

    uri = "https://john.doe@www.example.com:123/forum/questions/?tag=networking&order=newest#top";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "https");
    REQUIRE(uri.authority() == "john.doe@www.example.com:123");
    REQUIRE(uri.username() == "john.doe");
    REQUIRE(uri.user_info() == "john.doe");
    REQUIRE(uri.host() == "www.example.com");
    REQUIRE(uri.port() == 123);
    REQUIRE(uri.path() == "/forum/questions/");
    segments = uri.path_segments();
    REQUIRE(segments.size() == 2);
    REQUIRE(segments[0] == "forum");
    REQUIRE(segments[1] == "questions");
    REQUIRE(uri.query() == "tag=networking&order=newest");
    query_items = uri.query_items(false);
    REQUIRE(query_items.size() == 2);
    REQUIRE((query_items[0].first == "tag" && query_items[0].second == "networking"));
    REQUIRE((query_items[1].first == "order" && query_items[1].second == "newest"));
    REQUIRE(uri.fragment() == "top");

    uri = "ftp://ftp.is.co.za/rfc/rfc1808.txt";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "ftp");
    REQUIRE(uri.authority() == "ftp.is.co.za");
    REQUIRE(uri.host() == "ftp.is.co.za");
    REQUIRE(uri.port() == 21);
    REQUIRE(uri.path() == "/rfc/rfc1808.txt");
    segments = uri.path_segments();
    REQUIRE(segments.size() == 2);
    REQUIRE(segments[0] == "rfc");
    REQUIRE(segments[1] == "rfc1808.txt");


    uri = "http://www.ietf.org/rfc/rfc2396.txt";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "http");
    REQUIRE(uri.authority() == "www.ietf.org");
    REQUIRE(uri.host() == "www.ietf.org");
    REQUIRE(uri.port() == 80);
    REQUIRE(uri.path() == "/rfc/rfc2396.txt");
    segments = uri.path_segments();
    REQUIRE(segments.size() == 2);
    REQUIRE(segments[0] == "rfc");
    REQUIRE(segments[1] == "rfc2396.txt");


    uri = "ldap://[2001:db8::7]/c=GB?objectClass?one";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "ldap");
    REQUIRE(uri.authority() == "[2001:db8::7]");
    REQUIRE(uri.host() == "2001:db8::7");
    REQUIRE(uri.port() == 389);
    REQUIRE(uri.path() == "/c=GB");
    segments = uri.path_segments();
    REQUIRE(segments.size() == 1);
    REQUIRE(segments[0] == "c=GB");
    REQUIRE(uri.query() == "objectClass?one");
    query_items = uri.query_items(false);
    REQUIRE(query_items.size() == 1);
    REQUIRE((query_items[0].first == "objectClass?one" && query_items[0].second.empty()));

    uri = "mailto:John.Doe@example.com";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "mailto");
    REQUIRE(uri.path() == "John.Doe@example.com");

    uri = "news:comp.infosystems.www.servers.unix";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "news");
    REQUIRE(uri.path() == "comp.infosystems.www.servers.unix");

    uri = "tel:+1-816-555-1212";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "tel");
    REQUIRE(uri.path() == "+1-816-555-1212");

    uri = "telnet://192.0.2.16:80/";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "telnet");
    REQUIRE(uri.authority() == "192.0.2.16:80");
    REQUIRE(uri.host() == "192.0.2.16");
    REQUIRE(uri.port() == 80);
    REQUIRE(uri.path() == "/");

    uri = "urn:oasis:names:specification:docbook:dtd:xml:4.1.2";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "urn");
    REQUIRE(uri.path() == "oasis:names:specification:docbook:dtd:xml:4.1.2");

    uri = "file:///etc/hosts";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "file");
    REQUIRE(uri.path() == "/etc/hosts");
    segments = uri.path_segments();
    REQUIRE(segments.size() == 2);
    REQUIRE(segments[0] == "etc");
    REQUIRE(segments[1] == "hosts");

    uri = "foo://info.example.com?fred";
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "foo");
    REQUIRE(uri.host() == "info.example.com");
    REQUIRE(uri.path().empty());
    REQUIRE(uri.query() == "fred");

    // Test assignment with empty string
    uri = "";
    REQUIRE(uri.is_empty());
    REQUIRE(uri.scheme().empty());
    REQUIRE(uri.username().empty());
    REQUIRE(uri.password().empty());
    REQUIRE(uri.user_info().empty());
    REQUIRE(uri.host().empty());
    REQUIRE(uri.port() == -1);
    REQUIRE(uri.authority().empty());
    REQUIRE(uri.path().empty());
    REQUIRE(uri.query().empty());
    REQUIRE(uri.fragment().empty());
    REQUIRE(uri.str().empty());

    // Test swap mechanism
    uri = "https://bob:bobby@www.lunatech.com:8080/file;p=1?q=2#third";
    uri.swap(emptyUri);
    REQUIRE(uri.is_empty());
    REQUIRE(!emptyUri.is_empty());
    REQUIRE(emptyUri.scheme() == "https");
    REQUIRE(emptyUri.authority() == "bob:bobby@www.lunatech.com:8080");
    REQUIRE(emptyUri.username() == "bob");
    REQUIRE(emptyUri.password() == "bobby");
    REQUIRE(emptyUri.host() == "www.lunatech.com");
    REQUIRE(emptyUri.port() == 8080);
    REQUIRE(emptyUri.path() == "/file;p=1");
    segments = emptyUri.path_segments();
    REQUIRE(segments.size() == 1);
    REQUIRE(segments[0] == "file;p=1");
    REQUIRE(emptyUri.fragment() == "third");

    uri.swap(emptyUri);
    REQUIRE(emptyUri.is_empty());
    REQUIRE(!uri.is_empty());
    REQUIRE(uri.scheme() == "https");
    REQUIRE(uri.authority() == "bob:bobby@www.lunatech.com:8080");
    REQUIRE(uri.username() == "bob");
    REQUIRE(uri.password() == "bobby");
    REQUIRE(uri.host() == "www.lunatech.com");
    REQUIRE(uri.port() == 8080);
    REQUIRE(uri.path() == "/file;p=1");
    segments = uri.path_segments();
    REQUIRE(segments.size() == 1);
    REQUIRE(segments[0] == "file;p=1");
    REQUIRE(uri.fragment() == "third");

}
