# StudyAI — Analyseur de PDF intelligent

Application Qt/C++ qui transforme n'importe quel PDF en outils d'apprentissage grâce à l'API Claude (Anthropic).

---

## Fonctionnalités

| Icône | Fonctionnalité | Description |
|-------|---------------|-------------|
| 📋 | **Résumé** | Résumé structuré avec introduction, sections et conclusion |
| ❓ | **QCM** | Questionnaire à choix multiples interactif avec correction et explications |
| ⏱ | **Examen Chronométré** | Examen complet (QCM + Vrai/Faux + Questions ouvertes) avec minuteur |
| 🃏 | **Flashcards** | Cartes mémoire recto/verso à parcourir |
| 🎯 | **Points Clés** | Extraction des points essentiels avec niveaux d'importance |
| 📖 | **Glossaire** | Définitions des termes importants avec contexte d'utilisation |

---

## Prérequis

- **Qt 5.15+** ou **Qt 6.x**
- Compilateur C++17 (MSVC 2019+, GCC 9+, Clang 10+)
- Module Qt : `core`, `gui`, `widgets`, `network`
- Connexion Internet (appels API Anthropic)
- **Clé API Anthropic** (https://console.anthropic.com)

---

## Structure du projet

```
StudyAI/
├── StudyAI.pro          ← Fichier projet Qt
├── resources/
│   └── resources.qrc
└── src/
    ├── main.cpp
    ├── mainwindow.h/cpp       ← Fenêtre principale + drag & drop PDF
    ├── apihandler.h/cpp       ← Appels API Anthropic (Claude Sonnet)
    ├── resultdialog.h/cpp     ← Affichage Résumé / Points Clés / Glossaire
    ├── qcmwidget.h/cpp        ← QCM interactif avec navigation
    ├── examwidget.h/cpp       ← Examen chronométré avec minuteur
    ├── flashcardwidget.h/cpp  ← Flashcards recto/verso
    └── settingsdialog.h/cpp   ← Configuration clé API
```

---

## Compilation

### Via Qt Creator
1. Ouvrir `StudyAI.pro` dans Qt Creator
2. Configurer le kit de compilation (Qt 5.15+ ou 6.x)
3. `Build` → `Run`

### Via ligne de commande
```bash
cd StudyAI
qmake StudyAI.pro
make          # Linux/macOS
# ou
nmake         # Windows MSVC
```

---

## Configuration

1. Lancer l'application
2. Cliquer sur **⚙ Paramètres** dans la barre d'outils
3. Entrer votre clé API Anthropic (`sk-ant-...`)
4. Cliquer sur **Enregistrer**

La clé est sauvegardée localement via `QSettings` (registre Windows / fichier INI Linux).

---

## Utilisation

1. **Charger un PDF** : glisser-déposer ou cliquer sur la zone de dépôt
2. **Choisir une fonctionnalité** : cliquer sur le bouton désiré
3. **Paramétrer** (optionnel) : nombre de questions, durée de l'examen, etc.
4. **Analyser** : cliquer sur `✨ Analyser le document`
5. **Consulter le résultat** dans la fenêtre dédiée

---

## Architecture technique

### Flux de données
```
PDF (fichier) → base64 → QNetworkAccessManager → API Anthropic
                                                         ↓
                                              JSON structuré
                                                         ↓
              ResultDialog / QcmWidget / ExamWidget / FlashcardWidget
```

### Appel API
- Modèle : `claude-sonnet-4-20250514`
- Beta header : `pdfs-2024-09-25` (support natif PDF)
- Prompts système spécialisés par fonctionnalité
- Réponses 100% JSON pour parsing fiable

---

## Ajouter une fonctionnalité

1. **`apihandler.h`** : ajouter une valeur dans `enum class FeatureType`
2. **`apihandler.cpp`** : ajouter les cas dans `buildSystemPrompt()` et `buildUserPrompt()`
3. **`mainwindow.cpp`** : ajouter le bouton dans le vecteur `features`
4. **`mainwindow.cpp`** : ajouter le `case` dans `onResponseReady()`
5. Créer le widget d'affichage si nécessaire

---

## Licence

Projet éducatif libre. Utilise l'API Anthropic — respectez les conditions d'utilisation.

## 🆕 Nouveautés de cette mise à jour

- **🃏 Export Anki** : depuis l'écran Flashcards, le bouton « Exporter vers Anki (.txt) » génère un fichier texte tabulé directement importable dans Anki (Fichier → Importer), avec les catégories converties en tags.
- **💬 Discuter avec le document** : un nouveau bouton « Discuter » (page d'accueil et en-tête des résultats) ouvre une conversation multi-tour avec l'IA à propos du document chargé — pratique pour poser des questions de suivi au-delà des 7 fonctionnalités prédéfinies.
- **📤 Export multi-format amélioré** : le bouton d'export devient un menu déroulant proposant PDF (mise en forme avec titres/listes), Markdown (.md) et Word (.rtf), au lieu du simple texte brut imprimé précédemment.
