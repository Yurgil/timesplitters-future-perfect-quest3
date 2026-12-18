/* Drive the same mount, guest memory reads and edge filters used in VR. */
#include "../stereo_probe.c"
#include <assert.h>

enum {
    PLAYER = 0x100, MAIN = PLAYER + TSFP_PLAYER_MAIN_HAND, OFF = PLAYER + TSFP_PLAYER_OFF_HAND,
    CAMERA = 0x1400, VIEW = 0x1800, OWNER = 0x2000, BODY = 0x2400, ACTOR = 0x3000,
    AIM_POINT = ACTOR + 0xbb4, OTHER = 0x4000, OTHER_ACTOR = 0x4400,
    FIRE = 0x800, MELEE = 0x20
};
static uint8_t memory[0x800000];
static XrPosef hands[2];
static XrTime now;
static int geometry = 1, hits;

static void *resolve(void *host, uint32_t addr, uint32_t bytes, int write)
{
    (void)host;
    (void)write;
    return addr && addr < sizeof memory && bytes <= sizeof memory - addr ? memory + addr : NULL;
}

void xbox_GetGuestVirtualMemory(tsfp_guest_vm *vm)
{
    *vm = (tsfp_guest_vm){.resolve = resolve};
}

int tsfp_xr_geometry_enabled(void) { return geometry; }
int tsfp_xr_hand_pose(unsigned hand, XrPosef *anchor, XrPosef *pose)
{
    *anchor = (XrPosef){.orientation.w = 1};
    *pose = hands[hand];
    return 1;
}

static void put(uint32_t at, uint32_t value) { memcpy(memory + at, &value, 4); }
static void vector(uint32_t at, XrVector3f v) { memcpy(memory + at, &v, sizeof v); }

static void actor(uint32_t entity, uint32_t data, float x, float z)
{
    put(data, entity);
    put(entity + 0x7c, data);
    put(entity + 0x1cc, 0x3f800000);
    vector(entity + 0x64, (XrVector3f){x, -1.5f, z});
    vector(data + 0xbb4, (XrVector3f){x, 0, z});
}

static void setup(uint32_t id, int story)
{
    tsfp_stereo_melee_update(0, 0);
    memset(memory, 0, sizeof memory);
    put(0x007B0C7C, PLAYER);
    put(0x0078AD20, story ? 4 : 0);
    put(0x0079094C, TSFP_SCENE_MANSION);
    put(PLAYER + 0x114, 2);
    put(PLAYER + 8, CAMERA);
    put(PLAYER + 0x14, OWNER);
    put(PLAYER + 0x18, FIRE);
    put(PLAYER + 0x4c, MELEE);
    vector(PLAYER + 0xc0, (XrVector3f){0, 0, 1});
    put(CAMERA + TSFP_CAMERA_VIEW, VIEW);
    XrMatrix4x4f view;
    XrMatrix4x4f_CreateIdentity(&view);
    memcpy(memory + VIEW, &view, sizeof view);
    put(MAIN + TSFP_HAND_WEAPON_ID, id);
    put(MAIN + TSFP_HAND_VIEW_ENTITY, 0x6600);
    put(OFF + TSFP_HAND_WEAPON_ID, UINT32_MAX);
    put(0x0074C37C, 2);
    put(0x007A3580, OTHER_ACTOR);
    put(0x007A3584, ACTOR);
    actor(OTHER, OTHER_ACTOR, .8f, -.4f);
    actor(BODY, ACTOR, 0, -.65f);
    hands[0] = hands[1] = (XrPosef){.orientation.w = 1, .position = {-.5f, -.35f, -.45f}};
    now = 1000000000;
    hits = 0;
}

static int frame(float x, unsigned tracked)
{
    hands[1].position.x = x;
    now += 14000000;
    return tsfp_stereo_melee_update(now, tracked);
}

static void swing(int bat)
{
    for (int i = 0; i <= 24; ++i)
        assert(frame(-.5f + i * .04f, 3) == bat);
}

static void hit(void)
{
    XrVector3f direction;
    memcpy(&direction, memory + PLAYER + 0xc0, sizeof direction);
    assert(direction.z == (geometry ? -1.f : 1.f));
    ++hits;
}

static void check_contact(uint32_t id, int story)
{
    const int bat = id == TSFP_WEAPON_BASEBALL_BAT;
    setup(id, story);
    /* Poll the simulation throughout the gesture, as on a real frame. */
    unsigned edges = 0;
    for (int i = 0; i <= 24; ++i) {
        assert(frame(-.5f + i * .04f, 3) == bat);
        assert(!tsfp_stereo_melee_pressed(OFF, bat, 0));
        assert(!tsfp_stereo_melee_pressed(MAIN, !bat, 0));
        const uint32_t edge = tsfp_stereo_melee_pressed(MAIN, bat, 0);
        assert(!edge || edge == (bat ? FIRE : MELEE));
        edges += edge != 0;
        assert(!tsfp_stereo_melee_pressed(MAIN, bat, 0));
    }
    assert(edges == 1);
    assert(!tsfp_stereo_melee_target(MAIN, OTHER, OTHER_ACTOR + 0xbb4, hit));
    assert(!tsfp_stereo_melee_target(OFF, BODY, AIM_POINT, hit));
    assert(tsfp_stereo_melee_target(MAIN, BODY, AIM_POINT, hit) && hits == 1);
    assert(word(memory + PLAYER + 0xc8) == 0x3f800000);
    for (int i = 0; i < 45; ++i)
        frame(.46f, 3);
    assert(!tsfp_stereo_melee_target(MAIN, BODY, AIM_POINT, hit));
    for (int i = 0; i < 12; ++i)
        frame(.46f - i * .04f, 3);
    assert(tsfp_stereo_melee_pressed(MAIN, bat, 0) == (bat ? FIRE : MELEE));
    assert(frame(.1f, 0) == bat);
    assert(!tsfp_stereo_melee_target(MAIN, BODY, AIM_POINT, hit));
}

int main(void)
{
    check_contact(TSFP_WEAPON_PISTOL_9MM, 0);
    check_contact(TSFP_WEAPON_SOVIET_RIFLE, 1);
    check_contact(TSFP_WEAPON_BASEBALL_BAT, 0);
    check_contact(TSFP_WEAPON_BASEBALL_BAT, 1);

    setup(TSFP_WEAPON_PISTOL_9MM, 0);
    actor(BODY, ACTOR, 0, -1.5f);
    swing(0);
    assert(!tsfp_stereo_melee_pressed(MAIN, 0, 0));
    assert(!tsfp_stereo_melee_target(MAIN, BODY, AIM_POINT, hit));
    assert(tsfp_stereo_melee_pressed(MAIN, 1, FIRE) == FIRE);
    geometry = 0;
    assert(tsfp_stereo_melee_target(MAIN, BODY, AIM_POINT, hit) && hits == 1);
    geometry = 1;

    setup(TSFP_WEAPON_BASEBALL_BAT, 0);
    for (int i = 0; i < 100; ++i) {
        assert(frame(-.5f + i * .01f, 3));
        assert(!tsfp_stereo_melee_pressed(MAIN, 1, 0));
    }
    /* No physical attack button, including remapped buttons and pose loss. */
    assert(tsfp_stereo_melee_pressed(MAIN, 1, FIRE | 4) == 4);
    assert(tsfp_stereo_melee_pressed(MAIN, 0, MELEE | 4) == 4);
    assert(frame(-.2f, 0));
    assert(!tsfp_stereo_melee_pressed(MAIN, 1, FIRE));
    assert(frame(.05f, 3));
    now += 200000000;
    assert(frame(-.15f, 3) && frame(.35f, 3));
    assert(!tsfp_stereo_melee_pressed(MAIN, 1, 0));
    put(MAIN + TSFP_HAND_WEAPON_ID, TSFP_WEAPON_LX18);
    assert(!frame(0, 3) && !tsfp_stereo_melee_pressed(MAIN, 0, 0));
    put(PLAYER + 0x114, 0x20);
    put(MAIN + TSFP_HAND_WEAPON_ID, TSFP_WEAPON_BASEBALL_BAT);
    assert(!frame(0, 3));

    setup(TSFP_WEAPON_LX18, 0);
    put(OFF + TSFP_HAND_WEAPON_ID, TSFP_WEAPON_PISTOL_9MM);
    put(OFF + TSFP_HAND_VIEW_ENTITY, 0x6800);
    for (int i = 0; i < 10; ++i) {
        hands[0].position.x = -.5f + i * .04f;
        frame(.5f, 3);
    }
    assert(!tsfp_stereo_melee_pressed(MAIN, 0, 0));
    assert(tsfp_stereo_melee_pressed(OFF, 0, 0) == MELEE);
    put(OFF + TSFP_HAND_WEAPON_ID, TSFP_WEAPON_LX18);
    assert(!tsfp_stereo_melee_target(OFF, BODY, AIM_POINT, hit));
    /* A tip-only contact. Moving the camera alone must not arm a strike. */
    setup(TSFP_WEAPON_BASEBALL_BAT, 0);
    actor(BODY, ACTOR, 0, -1.22f);
    for (int i = 0; i < 10; ++i) {
        vector(VIEW + 48, (XrVector3f){i * .04f, 0, 0});
        assert(frame(-.5f, 3));
        assert(!tsfp_stereo_melee_pressed(MAIN, 1, 0));
    }
    vector(VIEW + 48, (XrVector3f){0});
    for (int i = 0; i < 10; ++i)
        assert(frame(-.5f + i * .04f, 3));
    assert(tsfp_stereo_melee_pressed(MAIN, 1, 0) == FIRE);
    tsfp_stereo_melee_update(0, 0);
    assert(!tsfp_stereo_melee_target(MAIN, BODY, AIM_POINT, hit));

    setup(TSFP_WEAPON_BASEBALL_BAT, 1);
    actor(BODY, ACTOR, 0, -1.22f);
    swing(1);
    assert(!tsfp_stereo_melee_pressed(MAIN, 1, 0));
    puts("PASS: melee and bat, misses, edge lifetime, aim restoration, tracking, weapon switch and dual wield");
    return 0;
}
