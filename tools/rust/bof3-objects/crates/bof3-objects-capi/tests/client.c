#include "bof3objects.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bof3objects_bytes string_bytes(const char *name) {
    bof3objects_bytes b = {(const uint8_t *)name, strlen(name)};
    return b;
}

static bof3objects_bytes load(const char *path) {
    FILE *f = fopen(path, "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long n = ftell(f);
    assert(n > 0);
    rewind(f);
    uint8_t *p = (uint8_t *)malloc((size_t)n);
    assert(p && fread(p, 1, (size_t)n, f) == (size_t)n);
    assert(!fclose(f));
    bof3objects_bytes b = {p, (size_t)n};
    return b;
}

static void allocate(bof3objects_output *out, size_t n) {
    for (size_t i = 0; i < n; i++) {
        out[i].capacity = out[i].required;
        out[i].data = (uint8_t *)malloc(out[i].capacity);
        assert(out[i].data);
        memset(out[i].data, 0xcc, out[i].capacity);
    }
}

int main(int argc, char **argv) {
    assert(bof3objects_abi_version() == BOF3OBJECTS_ABI);
    bof3objects_input inputs[8];
    bof3objects_output out[2];
    memset(inputs, 0, sizeof inputs);
    memset(out, 0, sizeof out);
    bof3objects_request r = {99, BOF3OBJECTS_EXECUTE, sizeof inputs[0], sizeof out[0],
                             inputs, 1, out, 2, {NULL, 0}};
    uint8_t guard = 0xcc;
    out[0].data = &guard;
    out[0].capacity = 1;
    assert(bof3objects_export(r).status == BOF3OBJECTS_INCOMPATIBLE && guard == 0xcc);
    r.abi = BOF3OBJECTS_ABI;
    assert(bof3objects_export(r).status == BOF3OBJECTS_INVALID && guard == 0xcc);
    r.count = 0;
    assert(bof3objects_export(r).status == BOF3OBJECTS_MISSING);
    if (argc == 1) return 0;
    assert(argc == 6);
    inputs[0].name = string_bytes("BIN/WORLD00/AREA001.EMI");
    inputs[1].name = string_bytes("BIN/WORLD00/AREA024.EMI");
    inputs[0].bytes = load(argv[1]);
    inputs[1].bytes = load(argv[2]);
    memset(out, 0, sizeof out);
    r.count = 2;
    r.phase = BOF3OBJECTS_COUNT;
    r.outputs = NULL;
    r.capacity = 0;
    bof3objects_result status = bof3objects_export(r);
    assert(status.status == 0 && status.count == 2);
    assert(bof3objects_index(r).status == 0);
    r.query = string_bytes("{\"entry\":13,\"source\":\"BIN/WORLD00/AREA001.EMI\"}");
    assert(bof3objects_query(r).status == 0);
    r.query.length = 0;
    r.outputs = out;
    r.capacity = 2;
    r.phase = BOF3OBJECTS_DESCRIBE;
    assert(!bof3objects_export(r).status);
    allocate(out, 2);
    r.phase = BOF3OBJECTS_EXECUTE;
    assert(!bof3objects_export(r).status);
    for (size_t i = 0; i < 2; i++) {
        inputs[i+2].kind = BOF3OBJECTS_PACKAGE;
        inputs[i+2].name = string_bytes(out[i].name);
        inputs[i+2].bytes.data = out[i].data;
        inputs[i+2].bytes.length = out[i].required;
    }
    bof3objects_bytes manifest = load(argv[3]);
    assert(!strcmp(out[1].name,"objects.json"));
    assert(out[1].required == manifest.length && !memcmp(manifest.data,out[1].data,manifest.length));
    inputs[4].kind = BOF3OBJECTS_PACKAGE;
    inputs[4].name = string_bytes("edits.json");
    inputs[4].bytes = load(argv[4]);
    bof3objects_output dest[2];
    memset(dest,0,sizeof dest);
    r.outputs = dest;
    r.count = 5;
    r.phase = BOF3OBJECTS_DESCRIBE;
    assert(!bof3objects_import(r).status);
    allocate(dest,2);
    dest[1].capacity--;
    r.phase = BOF3OBJECTS_EXECUTE;
    assert(bof3objects_import(r).status == BOF3OBJECTS_CAPACITY);
    for(size_t i=0;i<2;i++){
        assert(dest[i].required==inputs[i].bytes.length);
        for(size_t j=0;j<dest[i].required;j++) assert(dest[i].data[j]==0xcc);
    }
    dest[1].capacity++;
    uint8_t *second=dest[1].data;
    dest[1].data=dest[0].data;
    assert(bof3objects_import(r).status==BOF3OBJECTS_INVALID);
    dest[1].data=second;
    assert(!bof3objects_import(r).status);
    bof3objects_bytes expected=load(argv[5]);
    assert(expected.length==dest[0].required && !memcmp(dest[0].data,expected.data,expected.length));
    assert(!memcmp(dest[1].data,inputs[1].bytes.data,dest[1].required));
    for(size_t i=0;i<2;i++){
        inputs[i+5].kind=BOF3OBJECTS_CANDIDATE;
        inputs[i+5].name=inputs[i].name;
        inputs[i+5].bytes.data=dest[i].data;
        inputs[i+5].bytes.length=dest[i].required;
    }
    bof3objects_output report;
    memset(&report,0,sizeof report);
    r.count=7;
    r.phase=BOF3OBJECTS_DESCRIBE;
    r.outputs=&report;
    r.capacity=1;
    assert(!bof3objects_verify(r).status);
    allocate(&report,1);
    r.phase=BOF3OBJECTS_EXECUTE;
    assert(!bof3objects_verify(r).status);
    free(report.data);
    out[0].data[0]^=1;
    r.count=5;
    r.phase=BOF3OBJECTS_COUNT;
    r.outputs=NULL;
    r.capacity=0;
    assert(bof3objects_import(r).status==BOF3OBJECTS_STALE);
    for(size_t i=0;i<2;i++){
        free(out[i].data);
        free(dest[i].data);
        free((void *)inputs[i].bytes.data);
    }
    free((void *)inputs[4].bytes.data);
    free((void *)manifest.data);
    free((void *)expected.data);
    puts("BOF3 native round trip passed");
    return 0;
}
