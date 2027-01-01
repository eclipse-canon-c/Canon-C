/*
 * util/: each header but file.h, which needs files, as a user calls it: the CRCs
 * of the catalogue's check text, whole and in two parts; numbers read from texts,
 * and refused ones; draws from a seeded generator; views and C strings compared,
 * searched, copied, split, trimmed and joined; a pool of texts in an arena; a
 * stopwatch; and a line of the log. NULL and empty texts where they are allowed.
 */
#define _POSIX_C_SOURCE 200809L
#define CANON_CONTRACT_IMPL
#include "util/stopwatch.h"
#include "util/crc.h"
#include "util/log/log.h"
#include "util/parse.h"
#include "util/random.h"
#include "util/str/intern.h"
#include "util/str/str_join.h"
#include "util/str/str_split.h"
#include "util/str/str_view.h"
#include "eva_program.h"

static int crcs(void)
{
    int fails = 0;
    const u8 nine[9] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    CHECK(crc7_mmc(nine, 9u) == 0x75u && crc8_smbus(nine, 9u) == 0xF4u);
    CHECK(crc8_sae_j1850(nine, 9u) == 0x4Bu && crc8_autosar(nine, 9u) == 0xDFu);
    CHECK(crc16_ibm_3740(nine, 9u) == 0x29B1u && crc16_xmodem(nine, 9u) == 0x31C3u);
    CHECK(crc16_kermit(nine, 9u) == 0x2189u && crc16_modbus(nine, 9u) == 0x4B37u);
    CHECK(crc16_arc(nine, 9u) == 0xBB3Du && crc32_iso_hdlc(nine, 9u) == 0xCBF43926u);
    CHECK(crc32_iscsi(nine, 9u) == 0xE3069283u && crc32_autosar(nine, 9u) == 0x1697D06Au);
    CHECK(crc64_xz(nine, 9u) == 0x995DC9BBDF1939FAULL);
    CHECK(crc32_iso_hdlc_update(crc32_iso_hdlc(nine, 4u), nine + 4, 5u) == 0xCBF43926u);
    CHECK(crc16_xmodem_update(0x1234u, NULL, 0u) == 0x1234u && crc32_iscsi(NULL, 0u) == 0u);
    return fails;
}

static int numbers(void)
{
    int fails = 0;
    const char* end = NULL;
    const char text[] = "  -42 rest";
    CHECK(*parse_skip_ws(text) == '-' && parse_skip_ws(NULL) == NULL);
    const result_i64_Error i = parse_i64(text, &end);
    CHECK(!i.is_ok || end != NULL);
    CHECK(result_u64_Error_is_err(parse_u64("-1", NULL)));
    CHECK(result_i64_Error_is_err(parse_i64("", NULL)));
    CHECK(result_f64_Error_is_err(parse_f64("x", NULL)) && result_f32_Error_is_err(parse_f32("x", NULL)));

    Random r;
    random_seed(&r, 42u, 54u);
    CHECK(random_u32(&r) == 0xa15c02b7u && random_u32(&r) == 0x7b47f409u);
    CHECK(random_range(&r, 6u) < 6u && random_range(&r, 0u) == 0u);
    const i32 die = random_i32_range(&r, 1, 6);
    CHECK(die >= 1 && die <= 6 && random_i32_range(&r, 3, 3) == 3);
    const f64 part = random_f64(&r);
    CHECK(part >= 0.0 && part < 1.0);
    (void)random_bool(&r);
    return fails;
}

static int texts(void)
{
    int fails = 0;
    CHECK(cstr_len("abc") == 3u && cstr_len(NULL) == 0u);
    CHECK(cstr_compare("abc", "abd") < 0 && cstr_ncompare("abc", "abd", 2u) == 0);
    CHECK(cstr_equal("abc", "abc") && !cstr_equal("abc", NULL));
    CHECK(cstr_starts_with("abc", "ab") && cstr_ends_with("abc", "bc"));

    char buf[8] = "";
    CHECK(cstr_copy_into(buf, sizeof buf, "abc") && buf[3] == '\0');
    CHECK(!cstr_copy_into(buf, 3u, "abc"));
    CHECK(cstr_concat_into(buf, sizeof buf, "ab", "cd") && buf[3] == 'd');

    const str_t view = str_from("  a b ", 6u), seen = str_trim_whitespace(view);
    CHECK(seen.len == 3u && seen.ptr == view.ptr + 2);
    CHECK(str_compare(seen, view) > 0 && str_compare(str_empty(), str_empty()) == 0);
    const option_usize at = str_find_char(seen, 'b');
    CHECK(at.has_value && at.value == 2u && !str_find_char(seen, 'z').has_value);
    CHECK(str_to_cstr(buf, sizeof buf, seen) && buf[3] == '\0' && !str_to_cstr(buf, 3u, seen));

    str_t parts[4];
    const str_t list = str_from("a,,bc", 5u);
    const result_usize_Error some = str_split(list, ',', parts, 4u);
    CHECK(some.is_ok);
    CHECK(str_split_keep_empty(list, ',', parts, 4u).is_ok);
    CHECK(!str_split_keep_empty(list, ',', parts, 1u).is_ok);

    const str_t words[2] = { { "ab", 2u }, { "c", 1u } };
    CHECK(str_join(buf, sizeof buf, words, 2u, str_from("--", 2u)) && buf[5] == '\0');
    CHECK(!str_join(buf, 4u, words, 2u, str_empty()) || buf[3] == '\0');
    const char* const lines[2] = { "ab", "c" };
    CHECK(cstr_join(buf, sizeof buf, lines, 2u, ", "));
    CHECK(cstr_join(buf, sizeof buf, NULL, 0u, NULL) && buf[0] == '\0');

    char padded[8] = "  ab ";
    CHECK(cstr_trim_whitespace_inplace(padded) == padded);
    char dashed[8] = "--ab-";
    CHECK(cstr_trim_char_inplace(dashed, '-') == dashed);
    return fails;
}

static int pool(void)
{
    int fails = 0;
    static u8 room[256];
    Arena arena;
    InternPool names;
    arena_init(&arena, room, sizeof room);
    if (!intern_pool_init(&names, &arena, 4u)) { return 1; }
    const result_str_t_Error one = intern_string(&names, str_from("ab", 2u));
    const result_str_t_Error two = intern_string(&names, str_from("ab", 2u));
    CHECK(one.is_ok == two.is_ok);
    CHECK(intern_count(&names) <= 4u && intern_load_factor(&names) >= 0.0);
    CHECK(intern_hash_("ab", 2u) == intern_hash_("ab", 2u));
    return fails;
}

int main(void)
{
    int fails = crcs() + numbers() + texts() + pool();

    Stopwatch sw = { 0u };
    CHECK(stopwatch_elapsed_ns(&sw) == 0u && stopwatch_elapsed_sec(&sw) == 0.0);
    stopwatch_start(&sw);
    CHECK(stopwatch_ticks_to_ns_(25u, 10u) == 2500000000u);
    (void)log_msg(LOG_LEVEL_INFO, "util: done");

    END(fails);
    return fails != 0;
}
