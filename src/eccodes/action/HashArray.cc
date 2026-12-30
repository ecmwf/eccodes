/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "HashArray.h"
#include "sync/Mutex.h"

static eccodes::sync::Mutex mutex;

grib_action* grib_action_create_hash_array(grib_context* context,
                                           const char* name,
                                           grib_hash_array_value* hash_array,
                                           const char* basename, const char* name_space, const char* defaultkey,
                                           const char* masterDir, const char* localDir, const char* ecmfDir, int flags, int nofail)
{
    return new eccodes::action::HashArray(context, name, hash_array, basename, name_space, defaultkey, masterDir, localDir, ecmfDir, flags, nofail);
}

namespace eccodes::action
{

HashArray::HashArray(grib_context* context,
                     const char* name,
                     grib_hash_array_value* hash_array,
                     const char* basename, const char* name_space, const char* defaultkey,
                     const char* masterDir, const char* localDir, const char* ecmfDir, int flags, int nofail) :
    Gen(context, name, "hash_array", 0, NULL, NULL, flags, name_space, NULL)
{
    class_name_ = "action_class_hash_array";
    basename_ = basename ? grib_context_strdup_persistent(context, basename) : nullptr;
    masterDir_ = masterDir ? grib_context_strdup_persistent(context, masterDir) : nullptr;
    localDir_ = localDir ? grib_context_strdup_persistent(context, localDir) : nullptr;
    ecmfDir_ = ecmfDir ? grib_context_strdup_persistent(context, ecmfDir) : nullptr;
    defaultkey_ = defaultkey ? grib_context_strdup_persistent(context, defaultkey) : nullptr;
    nofail_ = nofail;
    hash_array_ = hash_array;

    if (hash_array) {
        grib_context_log(context, GRIB_LOG_FATAL, "%s: 'hash_array_list' not implemented", __func__);
        // grib_hash_array_value* ha = hash_array;
        // grib_trie* index = grib_trie_new(context);
        // while (ha) {
        //     ha->index = index;
        //     grib_trie_insert_no_replace(index, ha->name, ha);
        //     ha = ha->next;
        // }
    }
}

HashArray::~HashArray()
{
    // This is currently unset. So assert that it is NULL
    const grib_hash_array_value* v = hash_array_;
    ECCODES_ASSERT(v == NULL);
    // if (v)
    //     grib_trie_delete(v->index);
    // while (v) {
    //     grib_hash_array_value* n = v->next;
    //     grib_hash_array_value_delete(context_, v);
    //     v = n;
    // }

    grib_context_free_persistent(context_, masterDir_);
    grib_context_free_persistent(context_, localDir_);
    grib_context_free_persistent(context_, ecmfDir_);
    grib_context_free_persistent(context_, basename_);
}

void HashArray::dump(FILE* /*f*/, int /*lvl*/)
{
    // for (int i = 0; i < lvl; i++)
    //     grib_context_print(act->context, f, "     ");
    // printf("hash_array(%s) { \n", act->name);
    // for (int i = 0; i < lvl; i++)
    //     grib_context_print(act->context, f, "     ");
    // printf("}\n");
}

grib_hash_array_value* HashArray::get_hash_array_impl(grib_handle* h)
{
    char buf[4096] = { 0 };
    char master[1024] = { 0 };
    char local[1024] = { 0 };
    char ecmf[1024] = { 0 };
    char masterDir[GRIB_STRING_LENGTH] = { 0 };
    size_t lenMasterDir = GRIB_STRING_LENGTH;
    char localDir[GRIB_STRING_LENGTH] = { 0 };
    size_t lenLocalDir = GRIB_STRING_LENGTH;
    char ecmfDir[GRIB_STRING_LENGTH] = { 0 };
    size_t lenEcmfDir = GRIB_STRING_LENGTH;
    char key[4096] = { 0 };
    char* full = 0;
    int id;

    grib_context* context = context_;
    grib_hash_array_value* c = NULL;

    if (hash_array_ != NULL)
        return hash_array_;

    ECCODES_ASSERT(masterDir_);
    // Without its directory the name would be "/basename" i.e., an absolute path
    int err = grib_get_string(h, masterDir_, masterDir, &lenMasterDir);
    if (!err) {
        snprintf(buf, 4096, "%s/%s", masterDir, basename_);
        err = grib_recompose_name(h, NULL, buf, master, sizeof(master), 1);
    }
    if (err) {
        grib_context_log(context, GRIB_LOG_ERROR,
                         "unable to build name of directory %s", masterDir_);
        return NULL;
    }

    // The local files are optional: leave them out if their names cannot be built
    if (localDir_ && grib_get_string(h, localDir_, localDir, &lenLocalDir) == GRIB_SUCCESS) {
        snprintf(buf, 4096, "%s/%s", localDir, basename_);
        if (grib_recompose_name(h, NULL, buf, local, sizeof(local), 1) != GRIB_SUCCESS)
            local[0] = '\0';
    }

    if (ecmfDir_ && grib_get_string(h, ecmfDir_, ecmfDir, &lenEcmfDir) == GRIB_SUCCESS) {
        snprintf(buf, 4096, "%s/%s", ecmfDir, basename_);
        if (grib_recompose_name(h, NULL, buf, ecmf, sizeof(ecmf), 1) != GRIB_SUCCESS)
            ecmf[0] = '\0';
    }

    // Only the files which exist may identify an entry in the cache of hash arrays.
    // The names depend on the contents of the message (e.g. the centre and the versions of the
    // tables), so the number of names without a file is not limited by the definitions
    char* fullLocal = *local ? grib_context_full_defs_path(context, local) : NULL;
    char* fullEcmf = (!fullLocal && *ecmf) ? grib_context_full_defs_path(context, ecmf) : NULL;
    full = grib_context_full_defs_path(context, master);
    if (!full) {
        grib_context_log(context, GRIB_LOG_ERROR,
                         "unable to find definition file %s in %s:%s:%s\nDefinition files path=\"%s\"",
                         basename_, master, ecmf, local, context->grib_definition_files_path);
        return NULL;
    }

    snprintf(key, 4096, "%s%s%s", master, fullLocal ? local : "", fullEcmf ? ecmf : "");

    id = grib_itrie_get_id(h->context->hash_array_index, key);
    if (id < 0)
        return NULL;  // The cache is full
    if ((c = h->context->hash_array[id]) != NULL)
        return c;

    if (fullLocal) {
        c = grib_parse_hash_array_file(context, fullLocal);
        grib_context_log(h->context, GRIB_LOG_DEBUG,
                         "Loading hash_array %s from %s", name_, fullLocal);
    }
    else if (fullEcmf) {
        c = grib_parse_hash_array_file(context, fullEcmf);
        grib_context_log(h->context, GRIB_LOG_DEBUG,
                         "Loading hash_array %s from %s", name_, fullEcmf);
    }

    if (c) {
        grib_hash_array_value* last = c;
        while (last->next)
            last = last->next;
        last->next = grib_parse_hash_array_file(context, full);
    }
    else {
        c = grib_parse_hash_array_file(context, full);
    }
    full_path_ = full;

    grib_context_log(h->context, GRIB_LOG_DEBUG,
                     "Loading hash_array %s from %s", name_, full);

    if (c) {
        grib_trie* index = grib_trie_new(context);
        for (grib_hash_array_value* value = c; value; value = value->next) {
            value->index = index;
            grib_trie_insert_no_replace(index, value->name, value);
        }
    }
    // Last: only a complete entry may be shared, as there may be no memory for the index
    h->context->hash_array[id] = c;

    return c;
}

const char* HashArray::get_hash_array_full_path()
{
    return full_path_;
}


grib_hash_array_value* HashArray::get_hash_array(grib_handle* h)
{
    eccodes::sync::LockGuard<eccodes::sync::Mutex> lock(mutex);
    return get_hash_array_impl(h);
}

}  // namespace eccodes::action
