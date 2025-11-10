# 🎉 CI/CD Setup Complete - Quick Start Guide

## ✅ Fichiers créés

Votre pipeline CI/CD est maintenant configuré ! Voici les fichiers créés :

```
.github/workflows/
└── build.yaml                 # Pipeline principal GitHub Actions

docker/
├── Dockerfile.server          # Image Docker du serveur
├── Dockerfile.client          # Image Docker du client
├── docker-compose.yml         # Orchestration Docker
└── README.md                  # Documentation Docker complète

Scripts utiles/
├── test_ci_pipeline.sh        # Tester le build localement
├── validate_ci_setup.sh       # Valider la configuration
└── .dockerignore              # Exclusions Docker

Documentation/
├── CI_CD_README.md            # Guide complet du CI/CD
└── GITHUB_SETUP.md            # Configuration GitHub
```

## 🚀 Prochaines étapes

### 1️⃣ Tester localement (recommandé)

```bash
# Valider la configuration
./validate_ci_setup.sh

# Tester la compilation complète
./test_ci_pipeline.sh
```

### 2️⃣ Configurer GitHub

Avant de push, configurez votre repository GitHub :

1. **Activer GitHub Actions**
   - Settings > Actions > General
   - Allow all actions

2. **Configurer les permissions**
   - Settings > Actions > General > Workflow permissions
   - Sélectionner "Read and write permissions"

3. **(Optionnel) Protéger main**
   - Settings > Branches
   - Add rule pour "main"
   - Require status checks

📖 **Guide détaillé** : `cat GITHUB_SETUP.md`

### 3️⃣ Premier déploiement

```bash
# Ajouter tous les fichiers
git add .github/ docker/ *.sh *.md .dockerignore

# Commit
git commit -m "ci: setup CI/CD pipeline with Docker deployment"

# Push (déclenche le pipeline)
git push origin main
```

### 4️⃣ Suivre l'exécution

```bash
# Via GitHub CLI (si installé)
gh run watch

# Ou sur l'interface web
# https://github.com/VOTRE_REPO/actions
```

## 📊 Ce que fait le pipeline

### 🔨 Phase CI (Continuous Integration)

✅ **À chaque push** sur `main`, `dev` ou `develop` :

1. Checkout du code
2. Installation des dépendances (Conan, CMake, etc.)
3. Compilation du projet (serveur + client + plugins)
4. Vérification des binaires
5. Upload des artifacts (rétention 7 jours)

**Durée estimée** : 5-10 minutes

### 🐳 Phase CD (Continuous Deployment)

✅ **Si le build réussit** ET **push sur main/dev** :

1. Téléchargement des artifacts du build
2. Construction de l'image Docker serveur
3. Construction de l'image Docker client
4. Publication sur GitHub Container Registry (GHCR)

**Durée estimée** : 3-5 minutes

**Images créées** :
- `ghcr.io/OWNER/REPO/rtype-server:latest`
- `ghcr.io/OWNER/REPO/rtype-client:latest`

## 🎯 Utiliser les images Docker

### Pull des images

```bash
# Serveur
docker pull ghcr.io/epitechpge3-2025/g-cpp-500-cot-5-1-rtype-2/rtype-server:latest

# Client
docker pull ghcr.io/epitechpge3-2025/g-cpp-500-cot-5-1-rtype-2/rtype-client:latest
```

### Lancer le serveur

```bash
docker run -d \
  --name rtype-server \
  -p 4242:4242 \
  -p 8080:8080 \
  ghcr.io/epitechpge3-2025/g-cpp-500-cot-5-1-rtype-2/rtype-server:latest
```

### Avec Docker Compose

```bash
cd docker/
docker-compose up -d
```

📖 **Guide détaillé Docker** : `cat docker/README.md`

## 🔧 Configuration personnalisée

### Changer les ports

Éditez `docker/docker-compose.yml` :

```yaml
ports:
  - "4242:4242"  # Changez le premier chiffre pour l'hôte
```

### Modifier les variables d'environnement

Dans le workflow `.github/workflows/build.yaml` :

```yaml
env:
  BUILD_TYPE: Release        # ou Debug
  CONAN_VERSION: 2.0.17      # version Conan
```

### Ajouter des notifications

Voir `GITHUB_SETUP.md` section Notifications pour :
- Slack
- Discord
- Email

## 📈 Monitoring

### Via GitHub Actions

1. Aller sur https://github.com/VOTRE_REPO/actions
2. Cliquer sur un workflow run
3. Voir les logs détaillés de chaque étape

### Via CLI

```bash
# Lister les runs
gh run list

# Voir un run spécifique
gh run view RUN_ID --log

# Télécharger les artifacts
gh run download RUN_ID
```

### Status Badge

Ajoutez ce badge dans votre README :

```markdown
![CI/CD](https://github.com/EpitechPGE3-2025/G-CPP-500-COT-5-1-rtype-2/actions/workflows/build.yaml/badge.svg)
```

Résultat : ![CI/CD](https://github.com/EpitechPGE3-2025/G-CPP-500-COT-5-1-rtype-2/actions/workflows/build.yaml/badge.svg)

## 🐛 Dépannage rapide

### ❌ Build échoue

```bash
# Tester localement d'abord
./test_ci_pipeline.sh

# Vérifier les logs GitHub
gh run view --log
```

### ❌ Docker push échoue

1. Vérifier permissions : Settings > Actions > Workflow permissions
2. Vérifier que vous êtes sur `main` ou `dev`
3. Vérifier que le build CI a réussi

### ❌ Cannot pull image

```bash
# Créer un GitHub PAT
# Settings > Developer settings > Personal access tokens

# Login Docker
echo YOUR_TOKEN | docker login ghcr.io -u YOUR_USERNAME --password-stdin
```

## 📚 Documentation complète

- **CI/CD détaillé** : `CI_CD_README.md`
- **Configuration GitHub** : `GITHUB_SETUP.md`
- **Docker guide** : `docker/README.md`

## ✨ Fonctionnalités

✅ Compilation automatique à chaque push
✅ Tests de base des binaires
✅ Packaging Docker automatique
✅ Publication sur GHCR
✅ Cache Docker pour builds rapides
✅ Support multi-branches (main, dev, develop)
✅ Artifacts sauvegardés 7 jours
✅ Healthchecks Docker
✅ Images optimisées (<300 MB)

## 🎓 Commandes utiles

```bash
# Valider la config
./validate_ci_setup.sh

# Test local complet
./test_ci_pipeline.sh

# Voir les workflows
gh workflow list

# Déclencher manuellement
gh workflow run build.yaml

# Suivre l'exécution
gh run watch

# Lister les images Docker
docker images | grep rtype

# Logs serveur Docker
docker logs -f rtype-server
```

## 🎉 C'est tout !

Votre pipeline CI/CD est prêt. À chaque push :
1. ✅ Code compilé automatiquement
2. ✅ Tests exécutés
3. ✅ Images Docker créées
4. ✅ Déployées sur GHCR

**Bon développement ! 🚀**

---

**Questions ?** Consultez les docs ou ouvrez une issue.
