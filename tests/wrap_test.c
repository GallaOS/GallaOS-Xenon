/* wrap_text must count and cut by characters and never leave half a UTF-8 sequence in a line. */
#define main xenon_main
#include "../src/xenon-ui.c"
#undef main

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

/* 1 if every byte of s belongs to a complete, well-formed UTF-8 character */
static int utf8_ok(const char *s)
{
	const unsigned char *p = (const unsigned char *)s;
	while (*p) {
		int n = *p < 0x80 ? 0 : (*p & 0xE0) == 0xC0 ? 1 : (*p & 0xF0) == 0xE0 ? 2 : (*p & 0xF8) == 0xF0 ? 3 : -1;
		if (n < 0) return 0;
		p++;
		while (n--) if ((*p++ & 0xC0) != 0x80) return 0;
	}
	return 1;
}

int main(void)
{
	char o[4][64];
	int n;

	/* a long accented word with no spaces is cut between characters */
	n = wrap_text("Pok\xC3\xA9mon\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9", 7, 4, o);
	CHECK(n == 3);
	for (int i = 0; i < n; i++) CHECK(utf8_ok(o[i]) && text_len(o[i]) <= 7);

	/* the last line gets "..." and is also cut on a character boundary */
	n = wrap_text("\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9", 6, 1, o);
	CHECK(n == 1 && utf8_ok(o[0]) && text_len(o[0]) == 6 && !strcmp(o[0] + strlen(o[0]) - 3, "..."));

	/* length is in characters: 8 accented letters fit in an 8-character line (16 bytes) */
	n = wrap_text("\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9", 8, 3, o);
	CHECK(n == 1 && text_len(o[0]) == 8);

	/* plain ASCII wraps at spaces as before */
	n = wrap_text("Super Mario Bros 3", 10, 3, o);
	CHECK(n == 3 && !strcmp(o[0], "Super") && !strcmp(o[1], "Mario Bros") && !strcmp(o[2], "3"));
	n = wrap_text("The Legend of Zelda", 12, 3, o);
	CHECK(n == 2 && !strcmp(o[0], "The Legend") && !strcmp(o[1], "of Zelda"));
	n = wrap_text("A very long title that keeps going and going", 12, 2, o);
	CHECK(n == 2 && !strcmp(o[0], "A very long") && !strcmp(o[1] + strlen(o[1]) - 3, "..."));

	/* 3-byte characters (which the font draws as '?') must not overflow or split in the 64-byte line */
	{
		char big[300] = "";
		for (int i = 0; i < 40; i++) strcat(big, "\xE2\x98\x85");
		n = wrap_text(big, 40, 1, o);
		CHECK(n == 1 && utf8_ok(o[0]) && strlen(o[0]) < 64);
	}

	printf("wrap_text: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
