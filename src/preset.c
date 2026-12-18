#include "preset.h"
#include "rotor_presets.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>

#define PRESETS_DIR "presets/"

static void ensure_presets_dir() {
    struct stat st = {0};
    if (stat(PRESETS_DIR, &st) == -1) {
        mkdir(PRESETS_DIR, 0700);
    }
}

bool preset_save(const EnigmaMachine* machine, const char* presetName) {
    ensure_presets_dir();

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "name", presetName);

    // Rotors
    cJSON *rotors = cJSON_CreateArray();
    for (int i = 0; i < NUM_ROTORS; i++) {
        cJSON_AddItemToArray(rotors, cJSON_CreateString(machine->rotorNames[i]));
    }
    cJSON_AddItemToObject(root, "rotors", rotors);

    // Ring Settings
    cJSON *rings = cJSON_CreateIntArray(machine->ringSettings, NUM_ROTORS);
    cJSON_AddItemToObject(root, "ring_settings", rings);

    // Start Positions
    cJSON *starts = cJSON_CreateIntArray(machine->startPositions, NUM_ROTORS);
    cJSON_AddItemToObject(root, "start_positions", starts);

    // Reflector
    cJSON_AddStringToObject(root, "reflector", machine->reflector.name);

    // Plugboard
    cJSON *plugs = cJSON_CreateArray();
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (machine->plugboard.map[i] > i) { // only add each pair once
            cJSON *pair = cJSON_CreateArray();
            char from[2] = {'A' + i, '\0'};
            char to[2] = {'A' + machine->plugboard.map[i], '\0'};
            cJSON_AddItemToArray(pair, cJSON_CreateString(from));
            cJSON_AddItemToArray(pair, cJSON_CreateString(to));
            cJSON_AddItemToArray(plugs, pair);
        }
    }
    cJSON_AddItemToObject(root, "plugboard", plugs);

    char *jsonStr = cJSON_Print(root);
    char filePath[128];
    snprintf(filePath, sizeof(filePath), "%s%s.enigma", PRESETS_DIR, presetName);

    FILE *f = fopen(filePath, "w");
    if (f) {
        fputs(jsonStr, f);
        fclose(f);
    }

    cJSON_free(jsonStr);
    cJSON_Delete(root);

    return f != NULL;
}

bool preset_load(EnigmaMachine* machine, const char* presetName) {
    char filePath[128];
    snprintf(filePath, sizeof(filePath), "%s%s.enigma", PRESETS_DIR, presetName);

    FILE *f = fopen(filePath, "r");
    if (!f) return false;

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return false;
    }
    long len = ftell(f);
    rewind(f);
    char *data = len > 0 ? malloc((size_t)len + 1) : NULL;
    if (!data || fread(data, 1, len, f) != (size_t)len) {
        free(data);
        fclose(f);
        return false;
    }
    data[len] = 0;
    fclose(f);
    cJSON *root = cJSON_Parse(data);
    free(data);

    // Only apply a preset after all supplied fields pass validation.
    bool valid = false;
    EnigmaMachine next = createEnigmaMachine();
    if (!cJSON_IsObject(root)) goto done;
    cJSON *rotors = cJSON_GetObjectItem(root, "rotors");
    if (rotors) {
        if (!cJSON_IsArray(rotors) || cJSON_GetArraySize(rotors) != NUM_ROTORS) goto done;
        const char *names[NUM_ROTORS];
        for (int i = 0; i < NUM_ROTORS; i++) {
            names[i] = cJSON_GetStringValue(cJSON_GetArrayItem(rotors, i));
            if (!names[i]) goto done;
            int j = 0;
            while (j < numRotorPresets && strcmp(names[i], rotorPresets[j].name)) j++;
            if (j == numRotorPresets) goto done;
            for (int k = 0; k < i; k++)
                if (!strcmp(names[k], names[i])) goto done;
        }
        setRotorOrder(&next, names);
    }
    const char *keys[] = {"start_positions", "ring_settings"};
    for (int base = 0; base <= 1; base++) {
        cJSON *array = cJSON_GetObjectItem(root, keys[base]);
        if (!array) continue;
        if (!cJSON_IsArray(array) || cJSON_GetArraySize(array) != NUM_ROTORS) goto done;
        int values[NUM_ROTORS];
        for (int i = 0; i < NUM_ROTORS; i++) {
            cJSON *v = cJSON_GetArrayItem(array, i);
            if (!cJSON_IsNumber(v) || v->valuedouble != v->valueint ||
                v->valueint < base || v->valueint >= base + 26) goto done;
            values[i] = v->valueint;
        }
        if (base) setRingSettings(&next, values);
        else setStartPositions(&next, values);
    }
    cJSON *refl = cJSON_GetObjectItem(root, "reflector");
    if (refl && (!cJSON_IsString(refl) || strcmp(refl->valuestring, "UKW-B"))) goto done;
    cJSON *plugs = cJSON_GetObjectItem(root, "plugboard");
    if (plugs && !cJSON_IsArray(plugs)) goto done;
    cJSON *pair;
    cJSON_ArrayForEach(pair, plugs) {
        if (!cJSON_IsArray(pair) || cJSON_GetArraySize(pair) != 2) goto done;
        const char *a = cJSON_GetStringValue(cJSON_GetArrayItem(pair, 0));
        const char *b = cJSON_GetStringValue(cJSON_GetArrayItem(pair, 1));
        if (!a || !b || strlen(a) != 1 || strlen(b) != 1 ||
            !addPlugPairToMachine(&next, *a, *b)) goto done;
    }
    *machine = next;
    valid = true;
done:
    cJSON_Delete(root);
    return valid;
}

int preset_list(char names[][64], int maxPresets) {
    ensure_presets_dir();
    DIR *d = opendir(PRESETS_DIR);
    if (!d) return 0;

    int count = 0;
    struct dirent *dir;
    while ((dir = readdir(d)) != NULL && count < maxPresets) {
        char *ext = strrchr(dir->d_name, '.');
        if (ext && strcmp(ext, ".enigma") == 0) {
            size_t len = ext - dir->d_name;
            if (len >= 64) len = 63;
            memcpy(names[count], dir->d_name, len);
            names[count][len] = '\0';
            count++;
        }
    }
    closedir(d);
    return count;
}

bool preset_delete(const char *presetName) {
    char filePath[128];
    snprintf(filePath, sizeof(filePath), "%s%s.enigma", PRESETS_DIR, presetName);
    return remove(filePath) == 0;
}
