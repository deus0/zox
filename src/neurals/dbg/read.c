// a number of a brain's text, 0 if it's none
static byte brain_read_number(const char* word, float* value) {
    char* end;
    *value = word ? strtof(word, &end) : 0;
    return word && end != word && !*end;
}
