/*
PNG_DECODE.H

Shared 8-bit RGB/RGBA, non-interlaced PNG decoder for hud_hires.c and
mcc_preview_image.c. Validates chunk CRCs, ordering and exact zlib stream
consumption using port/third_party/zlib, then unfilters rows into RGBA bytes.
*/

#ifndef PNG_DECODE_H
#define PNG_DECODE_H

#include "zlib_prefixed.h"

#include <stdlib.h>
#include <string.h>

static inline unsigned long png_decode_be32(const unsigned char *p)
{
	return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
		((unsigned long)p[2] << 8) | p[3];
}

static inline unsigned char png_decode_paeth(unsigned char left, unsigned char up, unsigned char up_left)
{
	int estimate = (int)left + up - up_left;
	int to_left = abs(estimate - left), to_up = abs(estimate - up), to_up_left = abs(estimate - up_left);

	if (to_left <= to_up && to_left <= to_up_left)
		return left;
	return to_up <= to_up_left ? up : up_left;
}

/* Decodes an 8-bit RGB or RGBA, non-interlaced PNG into a malloc'd buffer of
width * height * 4 RGBA bytes (top row first, alpha 255 for RGB). Returns NULL
on malformed data, bad CRCs, unsupported chunks/formats or exceeded bounds.
Pass 0 for max_file_size or max_decoded_bytes to leave that bound unchecked. */
static inline unsigned char *png_decode_rgba(const unsigned char *data, unsigned long size,
	unsigned long max_file_size, unsigned long max_dimension, unsigned long max_decoded_bytes,
	unsigned long *width_out, unsigned long *height_out)
{
	unsigned long at = 8, width = 0, height = 0, channels = 0, stride = 0, compressed_size = 0;
	unsigned long filtered_size = 0, rgba_size = 0, row, x;
	int state = 0, ended = 0, palette = 0;
	unsigned char *compressed = NULL, *filtered = NULL, *pixels = NULL;
	uLongf output;
	uLong input;

	if (!data || !width_out || !height_out || size < 33 || (max_file_size && size > max_file_size) ||
		!max_dimension || max_dimension > 16384 || memcmp(data, "\x89PNG\r\n\x1a\n", 8))
		return NULL;
	compressed = malloc(size);
	if (!compressed)
		return NULL;
	while (at <= size - 12)
	{
		unsigned long length = png_decode_be32(data + at), k;
		const unsigned char *kind = data + at + 4, *body = data + at + 8;

		if (length > 0x7FFFFFFFUL || length > size - at - 12 ||
			crc32(0, kind, (uInt)(length + 4)) != png_decode_be32(body + length))
			goto failed;
		for (k = 0; k < 4; k++)
			if (!((kind[k] >= 'A' && kind[k] <= 'Z') || (kind[k] >= 'a' && kind[k] <= 'z')))
				goto failed;
		if (kind[2] & 32)
			goto failed;
		if (!state)
		{
			if (memcmp(kind, "IHDR", 4) || length != 13)
				goto failed;
			width = png_decode_be32(body);
			height = png_decode_be32(body + 4);
			if (!width || !height || width > max_dimension || height > max_dimension ||
				body[8] != 8 || (body[9] != 2 && body[9] != 6) || body[10] || body[11] || body[12])
				goto failed;
			/* max_dimension <= 16384 bounds filtered_size + rgba_size to 0x80004000 (< 4 GiB) */
			channels = body[9] == 2 ? 3UL : 4UL;
			stride = width * channels;
			filtered_size = (stride + 1) * height;
			rgba_size = width * height * 4;
			if (max_decoded_bytes && filtered_size + rgba_size > max_decoded_bytes)
				goto failed;
			state = 1;
		}
		else if (!memcmp(kind, "IDAT", 4))
		{
			if (state > 2)
				goto failed;
			memcpy(compressed + compressed_size, body, length);
			compressed_size += length;
			state = 2;
		}
		else if (!memcmp(kind, "IEND", 4))
		{
			if (length || state < 2 || !compressed_size || at + 12 != size)
				goto failed;
			ended = 1;
			break;
		}
		else
		{
			/* Optional RGB palettes do not change RGB/RGBA samples. Other
			critical chunks, duplicate headers and tRNS are unsupported. */
			if (!memcmp(kind, "PLTE", 4))
			{
				if (state != 1 || palette || !length || length > 768 || length % 3)
					goto failed;
				palette = 1;
			}
			else if (!(kind[0] & 32) || !memcmp(kind, "tRNS", 4))
				goto failed;
			if (state == 2)
				state = 3;
		}
		at += length + 12;
	}
	if (!ended)
		goto failed;
	filtered = malloc(filtered_size);
	pixels = filtered ? malloc(rgba_size) : NULL;
	if (!pixels)
		goto failed;
	output = filtered_size;
	input = compressed_size;
	if (uncompress2(filtered, &output, compressed, &input) != Z_OK ||
		output != filtered_size || input != compressed_size)
		goto failed;
	for (row = 0; row < height; row++)
	{
		const unsigned char *line = filtered + row * (stride + 1) + 1;
		unsigned char filter = line[-1];
		unsigned char *out = pixels + row * stride;
		const unsigned char *above = row ? out - stride : NULL;

		if (filter > 4)
			goto failed;
		if (!above && filter == 2)
			filter = 0;
		else if (!above && filter == 4)
			filter = 1;
		switch (filter)
		{
		case 0:
			memcpy(out, line, stride);
			break;
		case 1:
			/* Constant 4-byte offset lets compilers auto-vectorize RGBA rows. */
			memcpy(out, line, channels);
			if (channels == 4)
				for (x = 4; x < stride; x++)
					out[x] = (unsigned char)(line[x] + out[x - 4]);
			else
				for (x = 3; x < stride; x++)
					out[x] = (unsigned char)(line[x] + out[x - 3]);
			break;
		case 2:
			for (x = 0; x < stride; x++)
				out[x] = (unsigned char)(line[x] + above[x]);
			break;
		case 3:
			for (x = 0; x < channels; x++)
				out[x] = (unsigned char)(line[x] + (above ? above[x] : 0) / 2);
			for (x = channels; x < stride; x++)
				out[x] = (unsigned char)(line[x] + ((unsigned)out[x - channels] + (above ? above[x] : 0)) / 2);
			break;
		default:
			for (x = 0; x < channels; x++)
				out[x] = (unsigned char)(line[x] + above[x]);
			if (channels == 4)
				for (x = 4; x < stride; x++)
					out[x] = (unsigned char)(line[x] + png_decode_paeth(out[x - 4], above[x], above[x - 4]));
			else
				for (x = 3; x < stride; x++)
					out[x] = (unsigned char)(line[x] + png_decode_paeth(out[x - 3], above[x], above[x - 3]));
			break;
		}
	}
	if (channels == 3)
		for (x = width * height; x--; )
		{
			pixels[x * 4 + 3] = 255;
			pixels[x * 4 + 2] = pixels[x * 3 + 2];
			pixels[x * 4 + 1] = pixels[x * 3 + 1];
			pixels[x * 4 + 0] = pixels[x * 3 + 0];
		}
	*width_out = width;
	*height_out = height;
	free(filtered);
	free(compressed);
	return pixels;
failed:
	free(pixels);
	free(filtered);
	free(compressed);
	return NULL;
}

#endif
