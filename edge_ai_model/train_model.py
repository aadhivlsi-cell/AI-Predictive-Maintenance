import joblib
import pandas as pd
from sklearn.model_selection import train_test_split
from sklearn.ensemble import RandomForestClassifier
from sklearn.metrics import classification_report, accuracy_score

FEATURES = ["rms_g", "kurtosis", "temp_c", "crest_factor", "peak_freq_hz"]

def main():
    df = pd.read_csv("edge_ai_model/sensor_dataset.csv")
    X = df[FEATURES]
    y = df["label"]

    X_train, X_test, y_train, y_test = train_test_split(
        X, y, test_size=0.2, random_state=42, stratify=y
    )

    clf = RandomForestClassifier(n_estimators=50, max_depth=8, random_state=42)
    clf.fit(X_train, y_train)

    y_pred = clf.predict(X_test)
    print(f"Test Accuracy: {accuracy_score(y_test, y_pred):.4f}")
    print(classification_report(y_test, y_pred, target_names=["NORMAL", "WARNING", "CRITICAL"]))

    joblib.dump(clf, "edge_ai_model/pdm_rf_model.joblib")
    print("Model saved to edge_ai_model/pdm_rf_model.joblib")

if __name__ == "__main__":
    main()
