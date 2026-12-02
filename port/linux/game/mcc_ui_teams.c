/* MCC's in-game team picker uses the existing authenticated settings message.
 * Only its team byte is accepted; the ordinary pregame handler is untouched. */
#include "cseries.h"
#include "game/game.h"
#include "game/players.h"
#include "memory/data.h"
#include "networking/network_game_manager.h"
#include "networking/network_messages.h"
#include "networking/network_server_manager_internal.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "units/units.h"
#include "mcc_cache.h"
#include "mcc_ui_teams.h"
#include "server_team_switch.h"
#include <string.h>

struct mcc_team_respawn {
    boolean active;
    boolean no_statistics;
    long player_index;
    long unit_index;
};
static struct mcc_team_respawn mcc_team_respawns[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];

void mcc_ui_teams_reset(void)
{
    memset(mcc_team_respawns, 0, sizeof(mcc_team_respawns));
}

static void mcc_ui_team_respawn_track(long player_index, long unit_index)
{
    unsigned long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
    if (slot >= NUMBEROF(mcc_team_respawns) || unit_index == NONE) return;
    mcc_team_respawns[slot].active = TRUE;
    mcc_team_respawns[slot].no_statistics = FALSE;
    mcc_team_respawns[slot].player_index = player_index;
    mcc_team_respawns[slot].unit_index = unit_index;
}

void mcc_ui_team_respawn_damage(long player_index, long unit_index, boolean active)
{
    unsigned long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
    struct mcc_team_respawn *pending;
    if (!mcc_cache_tags_loaded() || slot >= NUMBEROF(mcc_team_respawns)) return;
    pending = &mcc_team_respawns[slot];
    if (pending->active && pending->player_index == player_index && pending->unit_index == unit_index)
        pending->no_statistics = active;
}

void mcc_ui_team_respawn_death(long *killer, long *object, long dead, boolean *friendly)
{
    unsigned long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(dead);
    struct mcc_team_respawn pending;
    struct player_datum *player;
    struct unit_datum *unit;
    if (!mcc_cache_tags_loaded() || slot >= NUMBEROF(mcc_team_respawns)) return;
    pending = mcc_team_respawns[slot];
    /* The next death consumes the record even if an unrelated death won the
     * race, or a recycled player/unit slot has a different salt. */
    mcc_team_respawns[slot].active = FALSE;
    if (!pending.active || !pending.no_statistics || pending.player_index != dead ||
        game_connection() != _game_connection_network_server ||
        !global_scenario || global_scenario->type != 1 ||
        !killer || !object || !friendly || *killer != dead ||
        *object != pending.unit_index || !*friendly) return;
    player = player_try_and_get(dead);
    unit = unit_try_and_get(pending.unit_index);
    if (!player || player->unit_index != pending.unit_index || !unit ||
        !TEST_FLAG(unit->object.damage_flags, _object_die_act_of_god_no_statistics_bit)) return;
    /* The native no-statistics death still invokes Slayer's score callback
     * as a suicide. Neutral attribution keeps the normal death, objectives
     * and respawn processing, and is replicated by the following engine hook. */
    *killer = NONE;
    *object = NONE;
    *friendly = FALSE;
}

boolean mcc_ui_team_balance_allows(short machine, short controller, short team)
{
    struct data_iterator iterator;
    struct player_datum *player;
    long counts[2] = {0, 0}, old_team = NONE;
    if (!VALID_INDEX(team, 2)) return FALSE;
    if (!game_variant_options_get()->auto_team_balance) return TRUE;
    data_iterator_new(&iterator, player_data);
    while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL) {
        if (player->quit_out_of_game || !VALID_INDEX(player->team_index, 2)) continue;
        ++counts[player->team_index];
        if (player->network_player_data.machine_index == machine &&
            player->network_player_data.controller_index == controller) old_team = player->team_index;
    }
    return old_team == team || (VALID_INDEX(old_team, 2) && counts[team] < counts[1 - team]);
}

static void mcc_ui_team_move(struct network_game *game, struct player_datum *player, long index, short team)
{
    struct network_player *identity = &player->network_player_data;
    long slot = identity->player_list_index;

    if (!mcc_ui_team_balance_allows(identity->machine_index, identity->controller_index, team)) return;
    game->players[slot].team_index = team;
    identity->team_index = team;
    player->team_index = team;
    if (player->unit_index != NONE) {
        mcc_ui_team_respawn_track(index, player->unit_index);
        unit_kill_no_statistics(player->unit_index);
    }
    network_event("mcc: player %ld requested team %d", slot, (int)team);
}

boolean mcc_ui_team_request(struct network_game_server *server,
    struct network_game_server_client_machine *machine, word *message, short size)
{
    struct network_game *game;
    if (!mcc_cache_tags_loaded() || !server) return FALSE;
    game = network_game_server_get_game(server);
    return game && mcc_level_name(game->map.name) &&
        server_team_switch_message(server, machine, message, size, mcc_ui_team_move);
}
