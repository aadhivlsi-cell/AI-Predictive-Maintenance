import numpy as np
import pandas as pd

def generate_dataset(n_samples=1500, seed=42):
    rng = np.random.default_rng(seed)
    n_normal = int(n_samples * 0.65)
    n_warn = int(n_samples * 0.20)
    n_crit = n_samples - n_normal - n_warn

    def make_class(count, rms_mu, rms_sd, kurt_mu, kurt_sd, temp_mu, temp_sd, crest_mu, crest_sd, freq_mu, freq_sd, label):
        return pd.DataFrame({
            "rms_g": np.clip(rng.normal(rms_mu, rms_sd, count), 0.1, 5.0),
            "kurtosis": np.clip(rng.normal(kurt_mu, kurt_sd, count), 1.5, 12.0),
            "temp_c": np.clip(rng.normal(temp_mu, temp_sd, count), 20.0, 120.0),
            "crest_factor": np.clip(rng.normal(crest_mu, crest_sd, count), 1.2, 8.0),
            "peak_freq_hz": np.clip(rng.normal(freq_mu, freq_sd, count), 5.0, 120.0),
            "label": label
        })

    df = pd.concat([
        make_class(n_normal, 0.45, 0.15, 2.8, 0.4, 42.0, 6.0, 2.1, 0.3, 28.0, 8.0, 0),
        make_class(n_warn,   1.35, 0.25, 4.6, 0.6, 68.0, 6.0, 3.6, 0.5, 58.0, 12.0, 1),
        make_class(n_crit,   2.40, 0.40, 6.8, 1.0, 88.0, 8.0, 5.1, 0.7, 82.0, 15.0, 2),
    ], ignore_index=True)

    return df.sample(frac=1.0, random_state=seed).reset_index(drop=True)

if __name__ == "__main__":
    df = generate_dataset()
    df.to_csv("edge_ai_model/sensor_dataset.csv", index=False)
    print(f"Saved {len(df)} samples to edge_ai_model/sensor_dataset.csv")
    print(df["label"].value_counts().sort_index())
