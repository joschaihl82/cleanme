/* AMALGAMATED OUTPUT START (entry: /home/josh/TinyTor/tinytor/main.c) */
/* BEGIN FILE: /home/josh/TinyTor/tinytor/main.c */
/*
 * This file is part of TinyTor.
 * Copyright (C) 2018  Marten4n6
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdio.h>
/* BEGIN FILE: /home/josh/TinyTor/tinytor/version.c */
/*
 * This file is part of TinyTor.
 * Copyright (C) 2018  Marten4n6
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/* BEGIN FILE: /home/josh/TinyTor/tinytor/version.h */

#define VERSION "0.0.1"

/* END FILE: /home/josh/TinyTor/tinytor/version.h */

/**
 * @return The current version of TinyTor.
 */
char *get_version() {
    return VERSION;
}
/* END FILE: /home/josh/TinyTor/tinytor/version.c */
/* BEGIN FILE: /home/josh/TinyTor/tinytor/consensus.c */
/*
 * This file is part of TinyTor.
 * Copyright (C) 2018  Marten4n6
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */


#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <stdbool.h>
#include <time.h>
/* BEGIN FILE: /home/josh/TinyTor/tinytor/onion_router.c */
/*
 * This file is part of TinyTor.
 * Copyright (C) 2018  Marten4n6
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/* BEGIN FILE: /home/josh/TinyTor/tinytor/onion_router.h */
#include <stdio.h>
/**
 * Represents an onion router.
 */
struct onion_router {
    char *nickname;
    char *ip;
    int clearnet_port;
    int tor_port;
    char *fingerprint;
    char *ntor_key;
};

/**
 * Enum class of all flags an onion router can have.
 */
typedef enum {
    FLAG_AUTHORITY,
    FLAG_BADEXIT,
    FLAG_EXIT,
    FLAG_FAST,
    FLAG_GUARD,
    FLAG_H2DIR,
    FLAG_NOEDCONSENSUS,
    FLAG_STABLE,
    FLAG_RUNNING,
    FLAG_VALID,
    FLAG_V2DIR
} Flag;

/**
 * @return The name of the given flag enum.
 */
char *get_flag_name(Flag flag);

/**
 * Format: http://AUTHORITY_IP:PORT/tor/server/fp/ONION_FINGERPRINT
 *
 * @return The URL to the descriptor which holds all of the onion router's keys.
 */
char *get_descriptor_url(struct onion_router);

/* END FILE: /home/josh/TinyTor/tinytor/onion_router.h */
/* BEGIN FILE: /home/josh/TinyTor/tinytor/utils.c */
/*
 * This file is part of TinyTor.
 * Copyright (C) 2018  Marten4n6
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/* BEGIN FILE: /home/josh/TinyTor/tinytor/utils.h */

/**
 * Combines two strings together.
 *
 * @return A pointer to the newly created string.
 */
char *append_string(char *s1, char *s2);

/* END FILE: /home/josh/TinyTor/tinytor/utils.h */


char *append_string(char *s1, char *s2) {
    char *result = malloc(strlen(s1) + strlen(s2) + 1); // (!) Leave space for \0

    strcpy(result, s1);
    strcat(result, s2);
    return result;
}
/* END FILE: /home/josh/TinyTor/tinytor/utils.c */

char *get_flag_name(Flag flag) {
    char *flag_names[] = {"Authority", "BadExit", "Exit", "Fast", "Guard", "H2Dir",
                          "NoEdConsensus", "Stable", "Running", "Valid", "V2Dir"};

    return flag_names[flag];
}

char *get_descriptor_url(struct onion_router router) {
    char *descriptor_url = NULL;
    char router_port[sizeof(router.clearnet_port) * 4 + 1];

    sprintf(router_port, "%d", router.clearnet_port);

    descriptor_url = append_string("http://", router.ip);
    descriptor_url = append_string(descriptor_url, append_string(":", router_port));
    descriptor_url = append_string(descriptor_url, "/tor/server/fp/");
    descriptor_url = append_string(descriptor_url, router.fingerprint);

    return descriptor_url;
}
/* END FILE: /home/josh/TinyTor/tinytor/onion_router.c */
/* BEGIN FILE: /home/josh/TinyTor/tinytor/consensus.h */

#include <bits/types/FILE.h>

/**
 * Represents a directory authority.
 */
struct directory_authority {
    char *nickname;
    char *ip;
    unsigned int clearnet_port;
    unsigned int tor_port;
};

/**
 * Array of all directory authorities.
 *
 * Taken from: https://consensus-health.torproject.org/
 */
static struct directory_authority DIRECTORY_AUTHORITIES[9] = {
        {"maatuska",   "171.25.193.9",    443,  80},
        {"tor26",      "86.59.21.38",     80,   443},
        {"longclaw",   "199.58.81.140",   80,   443},
        {"dizum",      "194.109.206.212", 80,   443},
        {"bastet",     "204.13.164.118",  80,   443},
        {"gabelmoo",   "131.188.40.189",  80,   443},
        {"moria1",     "128.31.0.34",     9131, 9101},
        {"dannenberg", "193.23.244.244",  80,   443},
        {"faravahar",  "154.35.175.225",  80,   443}
};

/**
 * The maximum amount of each list of Guard, Middle and Exit relays stored in the cache.
 */
#define MAX_CONSENSUS_SIZE 10

#define CONSENSUS_GUARD_INDEX  0
#define CONSENSUS_MIDDLE_INDEX 1
#define CONSENSUS_EXIT_INDEX   2

/**
 * Initializes the consensus cache.
 *
 * @param stream The HTTP or file stream to retrieve the consensus from.
 */
void consensus_init(FILE *stream);

/**
 * Cleans up any memory allocated by the consensus.
 */
void consensus_free();

/**
 * @return A random directory authority.
 */
struct directory_authority get_random_directory_authority();

/**
 * @return The URL to the consensus of the given directory authority.
 */
char *get_consensus_url(struct directory_authority authority);

/**
 * @return A random onion router.
 * @param relay_type Flag which can be FLAG_GUARD, FLAG_FAST or FLAG_EXIT.
 */
struct onion_router get_random_onion_router(Flag flag);

/* END FILE: /home/josh/TinyTor/tinytor/consensus.h */

/**
 * Multidimensional array which contains a list of Guard, Middle and Exit relays.
 */
struct onion_router CONSENSUS_CACHE[3][MAX_CONSENSUS_SIZE];

FILE *create_file_stream(char *file_path) {
    return fopen(file_path, "r");
}

FILE *create_http_stream(char *url) {
    // TODO -
}

void consensus_init(FILE *stream) {
    char read_buffer[128];

    const char LINE_TYPE_ONION_ROUTER[3] = "r ";
    const char LINE_TYPE_FLAGS[3] = "s ";
    const char LINE_TYPE_VERSION[3] = "v ";
    const char LINE_TYPE_ACCEPTED_PORTS[3] = "p ";

    // Temporarily store the onion router's values until it's flags
    // are known and it's then added to the cache.
    char *nickname, *ip, *fingerprint;
    int clearnet_port, tor_port;

    int added_guard_relays = 0;
    int added_middle_relays = 0;
    int added_exit_relays = 0;

    while ((fgets(read_buffer, 128, stream)) != NULL) {

        // Check if the consensus cache is full.
        if (added_guard_relays == MAX_CONSENSUS_SIZE &&
            added_middle_relays == MAX_CONSENSUS_SIZE &&
            added_exit_relays == MAX_CONSENSUS_SIZE) {
            break;
        }

        if (strncmp(read_buffer, LINE_TYPE_ONION_ROUTER, 2) == 0) {
            /*
             * This line is the start of the onion router:
             * r Neldoreth ABUk3UA9cp8I9+XXeBPvEnVs+o0 tJYdOgQvW+HfiWR+2gmgU8Yu4to 2018-06-29 07:40:08 185.13.39.197 443 80
             */
            char *token;
            int token_index = 0;
            char *str = strdup(read_buffer);

            while ((token = strsep(&str, " "))) {
                if (token_index == 1) {
                    nickname = token;
                } else if (token_index == 6) {
                    ip = token;
                } else if (token_index == 7) {
                    clearnet_port = atoi(token);
                } else if (token_index == 8) {
                    tor_port = atoi(token);
                }

                token_index++;
            }
        } else if (strncmp(read_buffer, LINE_TYPE_FLAGS, 2) == 0) {
            /*
             * This line contains the router's flags:
             * s Fast Guard HSDir Running Stable V2Dir Valid
             */
            char *token;
            char *str = strdup(read_buffer);

            bool valid_guard_relay = false;
            bool valid_middle_relay = false;
            bool valid_exit_relay = false;

            while ((token = strsep(&str, " ")) != NULL) {
                if (strcmp(token, get_flag_name(FLAG_EXIT)) == 0) {
                    valid_exit_relay = true;
                }
                if (strcmp(token, get_flag_name(FLAG_GUARD)) == 0) {
                    valid_guard_relay = true;
                }
                if (strcmp(token, get_flag_name(FLAG_FAST)) == 0) {
                    valid_middle_relay = true;
                }
            }

            struct onion_router created_onion_router = {nickname, ip, clearnet_port, tor_port, fingerprint};

            if (valid_guard_relay && added_guard_relays <= MAX_CONSENSUS_SIZE) {
                CONSENSUS_CACHE[CONSENSUS_GUARD_INDEX][added_guard_relays] = created_onion_router;
                added_guard_relays++;
            } else if (valid_middle_relay && added_middle_relays <= MAX_CONSENSUS_SIZE) {
                CONSENSUS_CACHE[CONSENSUS_MIDDLE_INDEX][added_middle_relays] = created_onion_router;
                added_middle_relays++;
            } else if (valid_exit_relay && added_exit_relays <= MAX_CONSENSUS_SIZE) {
                CONSENSUS_CACHE[CONSENSUS_EXIT_INDEX][added_exit_relays] = created_onion_router;
                added_exit_relays++;
            }
        } else if (strncmp(read_buffer, LINE_TYPE_VERSION, 2) == 0) {
            /*
             * This line contains the running Tor version.
             * v Tor 0.3.3.7
             */
        } else if (strncmp(read_buffer, LINE_TYPE_ACCEPTED_PORTS, 2) == 0) {
            /*
             * This line contains all allowed exit ports:
             * p reject 1-65535
             * p accept 80-443
             */
        }
    }

    fclose(stream);

    puts("[DEBUG] Using guard relays: ");
    for (int i = 0; i <= 10; i++) {
        struct onion_router relay = CONSENSUS_CACHE[CONSENSUS_GUARD_INDEX][i];

        printf("- %s (%s)\n", relay.nickname, relay.ip);
    }
    puts("[DEBUG] Using middle relays: ");
    for (int i = 0; i <= 10; i++) {
        struct onion_router relay = CONSENSUS_CACHE[CONSENSUS_MIDDLE_INDEX][i];

        printf("- %s (%s)\n", relay.nickname, relay.ip);
    }
    puts("[DEBUG] Using exit relays: ");
    for (int i = 0; i <= 10; i++) {
        struct onion_router relay = CONSENSUS_CACHE[CONSENSUS_EXIT_INDEX][i];

        printf("- %s (%s)\n", relay.nickname, relay.ip);
    }
}

void consensus_free() {
    memset(CONSENSUS_CACHE, 0, sizeof(CONSENSUS_CACHE));
}

struct directory_authority get_random_directory_authority() {
    int directory_size = sizeof(DIRECTORY_AUTHORITIES) / sizeof(*DIRECTORY_AUTHORITIES);

    srand((unsigned int) time(NULL));
    return DIRECTORY_AUTHORITIES[rand() % directory_size];
}

char *get_consensus_url(struct directory_authority authority) {
    char *consensus_url = NULL;
    char authority_port[sizeof(authority.clearnet_port) * 4 + 1];

    sprintf(authority_port, "%d", authority.clearnet_port);

    consensus_url = append_string("http://", authority.ip);
    consensus_url = append_string(consensus_url, append_string(":", authority_port));
    consensus_url = append_string(consensus_url, "/tor/status-vote/current/consensus");
    return consensus_url;
}

struct onion_router get_random_onion_router(Flag relay_type) {
    srand((unsigned int) time(NULL));

    if (relay_type == FLAG_GUARD) {
        return CONSENSUS_CACHE[0][rand() % MAX_CONSENSUS_SIZE];
    } else if (relay_type == FLAG_FAST) {
        return CONSENSUS_CACHE[1][rand() % MAX_CONSENSUS_SIZE];
    } else if (relay_type == FLAG_EXIT) {
        return CONSENSUS_CACHE[2][rand() % MAX_CONSENSUS_SIZE];
    }
}
/* END FILE: /home/josh/TinyTor/tinytor/consensus.c */

int main() {
    printf("[INFO] Starting TinyTor v%s...\n", get_version());

    struct directory_authority random_authority = get_random_directory_authority();
    char *consensus_url = get_consensus_url(random_authority);

    printf("[DEBUG] Using directory authority \"%s\"...\n", random_authority.nickname);
    printf("[DEBUG] Retrieving the consensus from: %s\n", consensus_url);

    consensus_init(create_file_stream("/tmp/consensus"));

    struct onion_router random_guard_relay = get_random_onion_router(FLAG_GUARD);
    struct onion_router random_middle_relay = get_random_onion_router(FLAG_FAST);
    struct onion_router random_exit_relay = get_random_onion_router(FLAG_EXIT);

    printf("[DEBUG] Creating a circuit...\n");
    printf("[DEBUG] Using random guard relay: %s\n", random_guard_relay.nickname);
    printf("[DEBUG] Using random middle relay: %s\n", random_middle_relay.nickname);
    printf("[DEBUG] Using random exit relay: %s\n", random_exit_relay.nickname);

    consensus_free();
    return 0;
}
/* END FILE: /home/josh/TinyTor/tinytor/main.c */
/* AMALGAMATED OUTPUT END (entry: /home/josh/TinyTor/tinytor/main.c) */
