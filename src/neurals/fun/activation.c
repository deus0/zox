static float neural_bounded_activation(double value) {
    if (value > neural_activation_limit) {
        return neural_activation_limit;
    }
    if (value < -neural_activation_limit) {
        return -neural_activation_limit;
    }
    return isnan(value) ? 0 : (float) value;
}

static float neural_nonlinearity(float value, neural_activation_kind kind) {
    switch (kind) {
        case neural_activation_relu: return value > 0 ? value : 0;
        case neural_activation_tanh: return tanhf(value);
        default: return value;
    }
}

static float neural_nonlinearity_slope(float value, neural_activation_kind kind) {
    switch (kind) {
        case neural_activation_relu: return value > 0 ? 1 : 0;
        case neural_activation_tanh: return 1 - value * value;
        default: return 1;
    }
}

// chances of each by how loud it is, all of them 1 together
static void neural_softmax(float* values, int count) {
    float largest = values[0];
    for (int i = 1; i < count; i++) {
        largest = fmaxf(largest, values[i]);
    }
    float total = 0;
    for (int i = 0; i < count; i++) {
        values[i] = expf(values[i] - largest);
        total += values[i];
    }
    for (int i = 0; i < count; i++) {
        values[i] /= total;
    }
}
