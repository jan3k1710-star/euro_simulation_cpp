import pandas as pd
import numpy as np

# ==========================================
# KONFIGURACJA
# ==========================================
RESULTS_PATH = "results.csv"
SHOOTOUTS_PATH = "shootouts.csv"
ELO_PATH = "Europe_elo_cleaned.csv"

MIN_DATE_RESULTS = "2021-01-01"    # ostatnie ~4-5 lat dla aktualnej formy bramkowej
MIN_DATE_SHOOTOUTS = "2000-01-01"  # dłuższe okno dla karnych (mała próba)

ONLY_BOTH_EUROPEAN = True          # True = tylko mecze EU vs EU; False = min. 1 drużyna z EU
USE_ADVANCED_WEIGHTS = True        # True = skala 1.0 - 3.0; False = Twoje 1 (Friendly) / 2 (reszta)
USE_TIME_DECAY = True              # True = starsze mecze mają mniejszą wagę (półokres ~2 lata)

# Mapowanie pełnych nazw z martj42/international_results na kody z Europe_elo_cleaned.csv
# (wszystkie 54 federacje UEFA obecne w pliku + aliasy nazw)
TEAM_TO_CODE = {
    "Albania": "AL",
    "Andorra": "AD",
    "Armenia": "AM",
    "Austria": "AT",
    "Azerbaijan": "AZ",
    "Belarus": "BY",
    "Belgium": "BE",
    "Bosnia and Herzegovina": "BA",
    "Bulgaria": "BG",
    "Croatia": "HR",
    "Cyprus": "CY",
    "Czech Republic": "CZ",
    "Czechia": "CZ",
    "Denmark": "DK",
    "England": "EN",
    "Estonia": "EE",
    "Faroe Islands": "FO",
    "Finland": "FI",
    "France": "FR",
    "Georgia": "GE",
    "Germany": "DE",
    "Gibraltar": "GI",
    "Greece": "GR",
    "Hungary": "HU",
    "Iceland": "IS",
    "Italy": "IT",
    "Kazakhstan": "KZ",
    "Kosovo": "KO",
    "Latvia": "LV",
    "Liechtenstein": "LI",
    "Lithuania": "LT",
    "Luxembourg": "LU",
    "Malta": "MT",
    "Moldova": "MD",
    "Montenegro": "ME",
    "Netherlands": "NL",
    "North Macedonia": "NM",
    "Macedonia": "NM",
    "Northern Ireland": "EI",
    "Norway": "NO",
    "Poland": "PL",
    "Portugal": "PT",
    "Republic of Ireland": "IE",
    "Ireland": "IE",
    "Romania": "RO",
    "Russia": "RU",
    "San Marino": "SM",
    "Scotland": "SQ",
    "Serbia": "RS",
    "Slovakia": "SK",
    "Slovenia": "SI",
    "Spain": "ES",
    "Sweden": "SE",
    "Switzerland": "CH",
    "Turkey": "TR",
    "Türkiye": "TR",
    "Ukraine": "UA",
    "Wales": "WA",
}


def compute_tournament_weight(tournament: str, advanced: bool = True) -> float:
    t = str(tournament).strip()
    if not advanced:
        return 1.0 if t == "Friendly" else 2.0

    if t in {"UEFA Euro", "FIFA World Cup"}:
        return 3.0
    if "qualification" in t.lower():
        return 2.0
    if t == "UEFA Nations League":
        return 1.5
    if t == "Friendly":
        return 1.0
    return 1.2  # mniejsze turnieje towarzyskie (np. Cyprus Tournament, King's Cup)


def clean_results(path: str) -> pd.DataFrame:
    df = pd.read_csv(path)
    df["date"] = pd.to_datetime(df["date"])
    df = df[df["date"] >= MIN_DATE_RESULTS].copy()

    # Usuwamy mecze bez wyniku (np. przyszłe zaplanowane spotkania z NaN)
    df = df.dropna(subset=["home_score", "away_score"])
    df["home_score"] = df["home_score"].astype(int)
    df["away_score"] = df["away_score"].astype(int)

    home_eu = df["home_team"].isin(TEAM_TO_CODE)
    away_eu = df["away_team"].isin(TEAM_TO_CODE)

    if ONLY_BOTH_EUROPEAN:
        df = df[home_eu & away_eu].copy()
        df["home_team"] = df["home_team"].map(TEAM_TO_CODE)
        df["away_team"] = df["away_team"].map(TEAM_TO_CODE)
    else:
        df = df[home_eu | away_eu].copy()
        df["home_team"] = df["home_team"].map(TEAM_TO_CODE).fillna("NON_EU")
        df["away_team"] = df["away_team"].map(TEAM_TO_CODE).fillna("NON_EU")

    # Waga turniejowa + opcjonalny zanik czasowy
    df["weight"] = df["tournament"].apply(
        lambda x: compute_tournament_weight(x, advanced=USE_ADVANCED_WEIGHTS)
    )

    if USE_TIME_DECAY:
        max_date = df["date"].max()
        years_ago = (max_date - df["date"]).dt.days / 365.25
        # lambda = 0.35 -> mecz sprzed 2 lat ma ~50% wagi obecnego, sprzed 4 lat ~25%
        df["weight"] = (df["weight"] * np.exp(-0.35 * years_ago)).round(4)

    # Usuwamy niepotrzebne kolumny (możesz też dopisać "country" jeśli nie używasz)
    df = df.drop(columns=["city", "neutral"], errors="ignore")
    df["date"] = df["date"].dt.strftime("%Y-%m-%d")

    return df


def clean_shootouts(path: str) -> pd.DataFrame:
    df = pd.read_csv(path)
    df["date"] = pd.to_datetime(df["date"])
    df = df[df["date"] >= MIN_DATE_SHOOTOUTS].copy()

    home_eu = df["home_team"].isin(TEAM_TO_CODE)
    away_eu = df["away_team"].isin(TEAM_TO_CODE)

    if ONLY_BOTH_EUROPEAN:
        df = df[home_eu & away_eu].copy()
        for col in ["home_team", "away_team", "winner", "first_shooter"]:
            df[col] = df[col].map(TEAM_TO_CODE)
    else:
        df = df[home_eu | away_eu].copy()
        for col in ["home_team", "away_team", "winner", "first_shooter"]:
            # Dla brakujących danych w first_shooter zostawiamy pustą wartość, spoza EU -> NON_EU
            is_missing = df[col].isna()
            df[col] = df[col].map(TEAM_TO_CODE).fillna("NON_EU")
            df.loc[is_missing, col] = np.nan

    df["date"] = df["date"].dt.strftime("%Y-%m-%d")
    return df


def build_master_dataset(elo_path: str, res_df: pd.DataFrame, sh_df: pd.DataFrame) -> pd.DataFrame:
    """Agreguje średnie bramkowe, zmienność formy oraz skuteczność karnych i łączy z ELO."""
    elo_df = pd.read_csv(elo_path, sep=";")
    # Zostawiamy tylko 54 drużyny z naszego słownika UEFA (odcinamy GL, MC, NS, VA)
    valid_codes = set(TEAM_TO_CODE.values())
    elo_df = elo_df[elo_df["team"].isin(valid_codes)].copy()

    # 1. Rozwijamy mecze do perspektywy pojedynczej drużyny (home + away razem)
    home_view = res_df[["home_team", "home_score", "away_score", "weight"]].rename(
        columns={"home_team": "team", "home_score": "gf", "away_score": "ga"}
    )
    away_view = res_df[["away_team", "away_score", "home_score", "weight"]].rename(
        columns={"away_team": "team", "away_score": "gf", "home_score": "ga"}
    )
    long_df = pd.concat([home_view, away_view], ignore_index=True)
    long_df = long_df[long_df["team"].isin(valid_codes)].copy()
    long_df["gd"] = long_df["gf"] - long_df["ga"]

    def agg_team(g: pd.DataFrame) -> pd.Series:
        w = g["weight"].values
        w_sum = w.sum()
        avg_gf = np.average(g["gf"], weights=w)
        avg_ga = np.average(g["ga"], weights=w)
        # Ważone odchylenie standardowe bilansu bramkowego -> miara nieprzewidywalności / wahań formy
        avg_gd = np.average(g["gd"], weights=w)
        gd_std = np.sqrt(np.average((g["gd"] - avg_gd) ** 2, weights=w))
        return pd.Series({
            "matches_sample": len(g),
            "avg_gf": round(avg_gf, 3),
            "avg_ga": round(avg_ga, 3),
            "form_volatility": round(gd_std, 3),
        })

    match_stats = long_df.groupby("team").apply(agg_team, include_groups=False).reset_index()

    # 2. Statystyki serii rzutów karnych (z wygładzaniem bayesowskim k=4 w stronę 0.50)
    sh_home = sh_df[["home_team", "winner"]].rename(columns={"home_team": "team"})
    sh_away = sh_df[["away_team", "winner"]].rename(columns={"away_team": "team"})
    sh_long = pd.concat([sh_home, sh_away], ignore_index=True)
    sh_long = sh_long[sh_long["team"].isin(valid_codes)].copy()
    sh_long["won"] = (sh_long["team"] == sh_long["winner"]).astype(int)

    sh_stats = sh_long.groupby("team").agg(
        pen_total=("won", "count"),
        pen_wins=("won", "sum"),
    ).reset_index()

    prior_k = 4.0  # 4 wirtualne serie ze skutecznością 50%
    sh_stats["penalty_wr"] = ((sh_stats["pen_wins"] + 0.5 * prior_k) / (sh_stats["pen_total"] + prior_k)).round(3)

    # 3. Łączymy wszystko z Europe_elo_cleaned.csv
    master = elo_df.merge(match_stats, on="team", how="left")
    master = master.merge(sh_stats[["team", "pen_total", "pen_wins", "penalty_wr"]], on="team", how="left")

    # Drużyny bez żadnej serii karnych dostają neutralne 0.500
    master["pen_total"] = master["pen_total"].fillna(0).astype(int)
    master["pen_wins"] = master["pen_wins"].fillna(0).astype(int)
    master["penalty_wr"] = master["penalty_wr"].fillna(0.500)
    master["matches_sample"] = master["matches_sample"].astype(int)

    return master


if __name__ == "__main__":
    results_eu = clean_results(RESULTS_PATH)
    shootouts_eu = clean_shootouts(SHOOTOUTS_PATH)

    results_eu.to_csv("results_europe_cleaned.csv", sep=";", index=False, encoding="utf-8")
    shootouts_eu.to_csv("shootouts_europe_cleaned.csv", sep=";", index=False, encoding="utf-8")

    master_df = build_master_dataset(ELO_PATH, results_eu, shootouts_eu)
    master_df.to_csv("europe_master_teams.csv", sep=";", index=False, encoding="utf-8")

    print(f"Zapisano {len(results_eu)} meczów -> results_europe_cleaned.csv")
    print(f"Zapisano {len(shootouts_eu)} serii karnych -> shootouts_europe_cleaned.csv")
    print(f"Zapisano {len(master_df)} drużyn -> europe_master_teams.csv")
    print("\nPodgląd TOP 10:")
    print(master_df.head(10).to_string(index=False))