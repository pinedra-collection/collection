/* ghreltest.c - Pinedra Collection's update check: GitHub's answer for a latest release read by ../ghrel.h.
 * Built and run on the PC:
 *
 *     cc -std=gnu11 -Wall -Wextra -o /tmp/ghreltest ports/config/tests/ghreltest.c && /tmp/ghreltest
 *
 * The answers are made here in the shape GitHub gives them (its members in its order, an uploader object in
 * each file, the release's text with escaped quotes and braces), none fetched. */
#include "../ghrel.h"

static int bad;

#define SHA "fdc0c684f3d1bae1d40ab3b4c30e8e98a3fd6f3d20c2919eb4ca62c480265c7e"
#define UPLOADER "\"uploader\": {\"login\": \"someone\", \"id\": 1, \"type\": \"User\", \"site_admin\": false}"

/* a release in GitHub's shape: TAG, then the files' members (each with its uploader) */
static char *release(const char *tag, const char *assets)
{
    static char s[8192];
    snprintf(s, sizeof s,
             "{\n  \"url\": \"https://api.github.com/repos/someone/game/releases/1\",\n"
             "  \"author\": {\"login\": \"someone\", \"id\": 1, \"name\": \"not the file\"},\n"
             "  \"tag_name\": \"%s\",\n  \"target_commitish\": \"main\",\n  \"name\": \"Game %s\",\n"
             "  \"draft\": false,\n  \"prerelease\": false,\n  \"assets\": [%s],\n"
             "  \"tarball_url\": \"https://api.github.com/repos/someone/game/tarball/%s\",\n"
             "  \"body\": \"**New:** a \\\"quoted\\\" word, braces { [ and a backslash \\\\ in the text.\"\n}\n",
             tag, tag, assets, tag);
    return s;
}

static void check(const char *what, const char *json, int ok_want, const char *tag, long long size)
{
    gh_asset a;
    int ok = gh_latest(json, "game-mister-", ".tar.gz", &a);
    if (ok != ok_want || (ok && (strcmp(a.tag, tag) || strcmp(a.sha, SHA) || a.size != size ||
                                 strncmp(a.url, "https://github.com/someone/game/releases/download/", 50)))) {
        printf("FAILED  %s: %d (tag %s, sha %s, size %lld, url %s)\n", what, ok, a.tag, a.sha, a.size, a.url);
        bad++;
    } else
        printf("ok      %s\n", what);
}

int main(void)
{
    char assets[4096];
    /* the checksum file first (its name starts as the package's does), then the package */
    snprintf(assets, sizeof assets,
             "{\"url\": \"u1\", \"id\": 11, \"name\": \"game-mister-0.7.sha256\", " UPLOADER ", \"size\": 169, "
             "\"digest\": \"sha256:d549e5da34e81812e3e72dc281de98ef8ebac82a890a9fd595cd4b99f17c6dfc\", "
             "\"browser_download_url\": \"https://github.com/someone/game/releases/download/0.7/game-mister-0.7.sha256\"},\n"
             "{\"url\": \"u2\", \"id\": 12, \"name\": \"game-mister-0.7.tar.gz\", \"label\": \"\", " UPLOADER ", "
             "\"content_type\": \"application/gzip\", \"state\": \"uploaded\", \"size\": 3653798, \"digest\": \"sha256:" SHA "\", "
             "\"download_count\": 7, \"browser_download_url\": "
             "\"https://github.com/someone/game/releases/download/0.7/game-mister-0.7.tar.gz\"}");
    check("the package among the files", release("0.7", assets), 1, "0.7", 3653798);

    /* a three-part version */
    char a3[4096];
    snprintf(a3, sizeof a3,
             "{\"name\": \"game-mister-0.8.2.tar.gz\", " UPLOADER ", \"size\": 12, \"digest\": \"sha256:" SHA "\", "
             "\"browser_download_url\": \"https://github.com/someone/game/releases/download/0.8.2/game-mister-0.8.2.tar.gz\"}");
    check("0.8.2", release("0.8.2", a3), 1, "0.8.2", 12);

    /* a file of another release's name, none of this one's */
    char a4[4096];
    snprintf(a4, sizeof a4,
             "{\"name\": \"game-mister-0.6.tar.gz\", \"size\": 12, \"digest\": \"sha256:" SHA "\", "
             "\"browser_download_url\": \"https://github.com/someone/game/releases/download/0.6/game-mister-0.6.tar.gz\"}");
    check("no file of the tag's", release("0.7", a4), 0, "", 0);

    /* GitHub names no digest (files uploaded before it did) */
    check("no digest", release("0.7", "{\"name\": \"game-mister-0.7.tar.gz\", \"size\": 12, \"digest\": null, "
                                      "\"browser_download_url\": \"https://github.com/someone/game/releases/download/0.7/"
                                      "game-mister-0.7.tar.gz\"}"), 0, "", 0);

    /* a tag with a "v": the version without it, and the file named by that (hust's v0.2.1, ikaruga-mister-0.2.1) */
    check("tag v0.7", release("v0.7", "{\"name\": \"game-mister-0.7.tar.gz\", \"size\": 12, \"digest\": \"sha256:" SHA
                                     "\", \"browser_download_url\": \"https://github.com/someone/game/releases/download/"
                                     "v0.7/game-mister-0.7.tar.gz\"}"), 1, "0.7", 12);
    check("tag v0.7, file with the v", release("v0.7", "{\"name\": \"game-mister-v0.7.tar.gz\", \"size\": 12, \"digest\": "
                                     "\"sha256:" SHA "\", \"browser_download_url\": \"https://github.com/someone/game/releases/"
                                     "download/v0.7/game-mister-v0.7.tar.gz\"}"), 0, "", 0);
    /* tags that are not versions */
    check("tag version", release("version", "{\"name\": \"game-mister-version.tar.gz\", \"size\": 12, \"digest\": "
                                     "\"sha256:" SHA "\", \"browser_download_url\": \"https://github.com/someone/game/releases/"
                                     "download/version/game-mister-version.tar.gz\"}"), 0, "", 0);
    check("tag 0.5-nightly", release("0.5-nightly", "{\"name\": \"game-mister-0.5-nightly.tar.gz\", \"size\": 12, "
                                     "\"digest\": \"sha256:" SHA "\", \"browser_download_url\": \"https://github.com/someone/"
                                     "game/releases/download/0.5-nightly/game-mister-0.5-nightly.tar.gz\"}"), 0, "", 0);

    /* an address elsewhere than github.com */
    check("address elsewhere", release("0.7", "{\"name\": \"game-mister-0.7.tar.gz\", \"size\": 12, \"digest\": \"sha256:"
                                       SHA "\", \"browser_download_url\": \"https://example.com/game-mister-0.7.tar.gz\"}"),
          0, "", 0);

    /* a digest that is not 64 hex digits */
    check("short digest", release("0.7", "{\"name\": \"game-mister-0.7.tar.gz\", \"size\": 12, \"digest\": \"sha256:abc\", "
                                         "\"browser_download_url\": \"https://github.com/someone/game/releases/download/0.7/"
                                         "game-mister-0.7.tar.gz\"}"), 0, "", 0);

    /* an answer cut short, an error's answer, nothing */
    char cut[8192];
    snprintf(cut, sizeof cut, "%s", release("0.7", assets));
    cut[strlen(cut) / 2] = 0;
    check("an answer cut short", cut, 0, "", 0);
    check("GitHub's limit", "{\"message\": \"API rate limit exceeded\", \"documentation_url\": \"https://docs.github.com\"}",
          0, "", 0);
    check("nothing", "", 0, "", 0);

    /* the notes: the escapes undone into UTF-8 (a right single quote, an emoji's surrogate pair, \r out) */
    char *body = gh_body("{\"tag_name\": \"0.7\", \"body\": \"**New:**\\r\\n- a \\\"word\\\", it\\u2019s \\\\ \\ud83c\\udfae end\"}");
    const char *body_want = "**New:**\n- a \"word\", it\xE2\x80\x99s \\ \xF0\x9F\x8E\xAE end";
    if (!body || strcmp(body, body_want)) {
        printf("FAILED  the notes: %s\n", body ? body : "(none)");
        bad++;
    } else
        printf("ok      the notes\n");
    free(body);
    body = gh_body("{\"tag_name\": \"0.7\", \"body\": null}");
    if (body) {
        printf("FAILED  no notes: %s\n", body);
        bad++;
    } else
        printf("ok      no notes\n");
    free(body);
    body = gh_body(release("0.7", assets));
    if (!body || strcmp(body, "**New:** a \"quoted\" word, braces { [ and a backslash \\ in the text.")) {
        printf("FAILED  the notes after the files: %s\n", body ? body : "(none)");
        bad++;
    } else
        printf("ok      the notes after the files\n");
    free(body);

    printf(bad ? "FAIL\n" : "PASS\n");
    return bad != 0;
}
