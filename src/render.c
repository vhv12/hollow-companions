#include "miso.h"

#define ROW_END 65535

typedef struct {
    int x;
    int y;
    int height;
    const uint32_t *data;
#ifdef MISO_WINDOWS_MOTION
    const uint32_t *coats[MISO_COATS - 1];
#endif
} Sprite;

#ifdef MISO_WINDOWS_MOTION
#include "windows_sprites.h"
#else
#include "sprites.h"
#endif

static uint32_t over(uint32_t src, uint32_t dst) {
    unsigned alpha = src >> 24;
    if (alpha == 255 || dst == 0) return src;
    unsigned remain = 255 - alpha;
    uint32_t result = 0;
    for (unsigned shift = 0; shift <= 24; shift += 8) {
        unsigned from = (src >> shift) & 255;
        unsigned under = (dst >> shift) & 255;
        result |= (from + (under * remain + 127) / 255) << shift;
    }
    return result;
}

static void place(uint32_t *destination, const Sprite *sprite, int dx, int dy, int coat) {
    const uint32_t *data = sprite->data;
#ifdef MISO_WINDOWS_MOTION
    if (coat > MISO_COAT_ORANGE && coat < MISO_COATS && sprite->coats[coat - 1])
        data = sprite->coats[coat - 1];
#else
    (void)coat;
#endif
    for (int row = 0; row < sprite->height; ++row) {
        uint32_t *line = destination + (sprite->y + dy + row) * MISO_WIDTH + sprite->x + dx;
        while (*data != ROW_END) {
            unsigned start = *data++;
            unsigned length = *data++;
            for (unsigned i = start; i < start + length; ++i) {
                line[i] = over(*data++, line[i]);
            }
        }
        ++data;
    }
}

void miso_render(uint32_t *destination, const MisoVisual *visual) {
    static const Sprite *const faces[] = { &eyes_open, &eyes_blink, &eyes_left, &eyes_right, &eyes_sleep };
    static const Sprite *const resting[] = { &paw_left_rest, &paw_right_rest };
    static const Sprite *const sleeping[] = { &paw_left_sleep, &paw_right_sleep };
    static const Sprite *const mice[] = { &mouse_active, &mouse_left, &mouse_right, &mouse_both };
    const Sprite *eyes = faces[visual->eyes];
    int coat = 0;
#ifdef MISO_WINDOWS_MOTION
    coat = visual->coat;
    if (visual->eyes != EYES_SLEEP && visual->eyes != EYES_BLINK)
        eyes = gaze_eyes[visual->gaze_y + MISO_GAZE_Y][visual->gaze_x + MISO_GAZE_X];
#endif

    for (int i = 0; i < MISO_WIDTH * MISO_HEIGHT; ++i) destination[i] = 0;
    place(destination, visual->asleep ? &tail_asleep : &tail_awake, 0, 0, coat);
    place(destination, &body, 0, 0, coat);
    place(destination, &desk, 0, 0, coat);
    for (int hand = LEFT; hand <= RIGHT; ++hand) {
        if (visual->key[hand] >= 0) place(destination, &key_sprites[visual->key[hand]], 0, 0, coat);
    }
    place(destination, visual->mouse || visual->reach ? mice[visual->buttons] : &mouse_idle,
          visual->mouse_x, visual->mouse_y, coat);
    for (int hand = LEFT; hand <= RIGHT; ++hand) {
        const Sprite *paw = visual->asleep ? sleeping[hand] : resting[hand];
        if (hand == RIGHT && visual->reach == MISO_REACH_STEPS) {
            paw = mouse_paws[visual->mouse_y + MISO_MOUSE_Y][visual->mouse_x + MISO_MOUSE_X];
        } else if (hand == RIGHT && visual->reach) {
            paw = reaching_paws[visual->reach - 1];
        } else if (visual->tap[hand]) {
            paw = typing_paws[visual->key[hand]][visual->tap[hand] - 1];
        }
        place(destination, paw, 0, 0, coat);
    }
    place(destination, &head, visual->head_x, visual->head_y, coat);
    place(destination, eyes, visual->head_x, visual->head_y, coat);
    if (visual->asleep && visual->dreams != 3) place(destination, &zzz, 0, -visual->dreams * 3, coat);
}

static uint32_t interpolate(uint32_t a, uint32_t b, unsigned ratio) {
    uint32_t result = 0;
    for (unsigned shift = 0; shift <= 24; shift += 8) {
        unsigned c1 = (a >> shift) & 255;
        unsigned c2 = (b >> shift) & 255;
        result |= ((c1 * (256 - ratio) + c2 * ratio + 128) >> 8) << shift;
    }
    return result;
}

void miso_scale(uint32_t *destination, int width, int height, const uint32_t *frame) {
    if (width == MISO_WIDTH && height == MISO_HEIGHT) {
        for (int i = 0; i < width * height; ++i) destination[i] = frame[i];
        return;
    }
    unsigned x_step = ((MISO_WIDTH - 1) << 16) / (unsigned)(width - 1);
    unsigned y_step = ((MISO_HEIGHT - 1) << 16) / (unsigned)(height - 1);
    for (int y = 0; y < height; ++y) {
        unsigned source_y = (unsigned)y * y_step;
        unsigned row = source_y >> 16;
        unsigned next_row = row < MISO_HEIGHT - 1 ? row + 1 : row;
        unsigned vertical = (source_y >> 8) & 255;
        for (int x = 0; x < width; ++x) {
            unsigned source_x = (unsigned)x * x_step;
            unsigned column = source_x >> 16;
            unsigned next_column = column < MISO_WIDTH - 1 ? column + 1 : column;
            unsigned horizontal = (source_x >> 8) & 255;
            uint32_t top = interpolate(frame[row * MISO_WIDTH + column], frame[row * MISO_WIDTH + next_column], horizontal);
            uint32_t bottom = interpolate(frame[next_row * MISO_WIDTH + column], frame[next_row * MISO_WIDTH + next_column], horizontal);
            *destination++ = interpolate(top, bottom, vertical);
        }
    }
}
