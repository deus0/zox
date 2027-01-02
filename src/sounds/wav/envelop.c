// Apply an attack or dampen effect to the given sound value based on the current time.
// The attack effect is applied when time < attackTime, and the dampen effect is applied when time > dampenTime.
// The sound value is multiplied by a factor ranging from 0 (silence) to 1 (original sound value).

float envelope(float time, float total_time, float attack, float dampen) {
    if (time < attack) {
        // soundValue = soundValue * (i / (sampleRate * attack));
        // return value * attack;
        return time / attack;
        // value *= (i / (total_sound_samples * attack));
    } else if (time >= dampen) { 
        // Apply exponential dampen effect
        float time_since_dampen = time - dampen;
        //float dampen_factor = 1.0 - exp(-(time_since_dampen) / 0.1);
        //return value * dampen_factor;
        float dampen_factor = 1.0 - (time_since_dampen / (total_time - dampen));
        if (dampen_factor < 0)
        {
            dampen_factor = 0;
        }
        return pow(dampen_factor, 4);
    }
    return 1.0f;
}
