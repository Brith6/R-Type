# 🔐 Configuration GitHub Actions - R-Type CI/CD

Ce guide explique comment configurer votre repository GitHub pour utiliser le pipeline CI/CD.

## 📋 Prérequis

Avant de commencer, assurez-vous d'avoir :
- ✅ Un repository GitHub (public ou privé)
- ✅ Droits d'administration sur le repository
- ✅ GitHub Actions activé

## 🔧 Configuration du Repository

### 1️⃣ Activer GitHub Actions

1. Allez dans **Settings** de votre repository
2. Dans le menu latéral, cliquez sur **Actions** > **General**
3. Sous **Actions permissions**, sélectionnez :
   - ✅ **Allow all actions and reusable workflows**

### 2️⃣ Activer GitHub Container Registry (GHCR)

#### Configuration des permissions

1. Allez dans **Settings** > **Actions** > **General**
2. Scrollez jusqu'à **Workflow permissions**
3. Sélectionnez :
   - ✅ **Read and write permissions**
   - ✅ **Allow GitHub Actions to create and approve pull requests**

#### Rendre les packages publics (optionnel)

1. Allez sur la page de votre repository
2. Cliquez sur **Packages** dans la barre latérale droite
3. Pour chaque package (rtype-server, rtype-client) :
   - Cliquez sur **Package settings**
   - Scrollez jusqu'à **Danger Zone**
   - Cliquez sur **Change visibility** > **Public**

### 3️⃣ Configuration des Branches protégées

Pour éviter les commits directs sur `main` :

1. **Settings** > **Branches**
2. Cliquez sur **Add branch protection rule**
3. Branch name pattern : `main`
4. Activez :
   - ✅ **Require a pull request before merging**
   - ✅ **Require status checks to pass before merging**
     - Recherchez et ajoutez : `build-and-test`
   - ✅ **Require branches to be up to date before merging**

## 🎯 Secrets et Variables

### Secrets automatiques (déjà disponibles)

GitHub fournit automatiquement :

| Secret | Description | Utilisation |
|--------|-------------|-------------|
| `GITHUB_TOKEN` | Token d'authentification automatique | Push vers GHCR, checkout privé |
| `GITHUB_ACTOR` | Nom d'utilisateur qui a déclenché le workflow | Login Docker |
| `GITHUB_REPOSITORY` | Nom du repository (owner/repo) | Tags Docker |

### Secrets personnalisés (optionnels)

Si vous voulez ajouter des secrets personnalisés :

1. **Settings** > **Secrets and variables** > **Actions**
2. Cliquez sur **New repository secret**

#### Exemples de secrets utiles :

```yaml
# Pour notifications Slack (optionnel)
SLACK_WEBHOOK_URL: https://hooks.slack.com/services/XXX/YYY/ZZZ

# Pour notifications Discord (optionnel)
DISCORD_WEBHOOK: https://discord.com/api/webhooks/XXX/YYY

# Pour déploiement sur serveur distant (optionnel)
SSH_PRIVATE_KEY: -----BEGIN OPENSSH PRIVATE KEY-----...
DEPLOY_HOST: your-server.com
DEPLOY_USER: deploy-user
```

### Variables d'environnement

Pour définir des variables globales :

1. **Settings** > **Secrets and variables** > **Actions**
2. Onglet **Variables**
3. Cliquez sur **New repository variable**

```yaml
# Exemple de variables
BUILD_TYPE: Release
DOCKER_REGISTRY: ghcr.io
```

## 🔐 Authentification Docker

### Pour pull les images privées

Les images sont publiées sur GitHub Container Registry. Pour y accéder :

#### 1. Créer un Personal Access Token (PAT)

1. Allez sur **GitHub** > **Settings** (votre profil)
2. **Developer settings** > **Personal access tokens** > **Tokens (classic)**
3. Cliquez sur **Generate new token (classic)**
4. Sélectionnez les scopes :
   - ✅ `read:packages` (pour pull)
   - ✅ `write:packages` (pour push - admin seulement)
   - ✅ `delete:packages` (pour supprimer - admin seulement)
5. Générez et **copiez le token** (vous ne le verrez qu'une fois !)

#### 2. Login Docker avec le PAT

```bash
# Sur votre machine locale
echo YOUR_GITHUB_TOKEN | docker login ghcr.io -u YOUR_GITHUB_USERNAME --password-stdin

# Ou avec variable d'environnement
export GITHUB_TOKEN=ghp_xxxxxxxxxxxx
echo $GITHUB_TOKEN | docker login ghcr.io -u YOUR_USERNAME --password-stdin
```

#### 3. Utiliser dans un autre CI/CD

Si vous voulez utiliser les images dans un autre système CI/CD :

```yaml
# Exemple GitLab CI
docker_pull:
  script:
    - echo $GITHUB_TOKEN | docker login ghcr.io -u $GITHUB_USER --password-stdin
    - docker pull ghcr.io/owner/repo/rtype-server:latest
```

## 📊 Status Badges

Ajoutez des badges de statut dans votre README :

### Badge de CI/CD

```markdown
![CI/CD Pipeline](https://github.com/EpitechPGE3-2025/G-CPP-500-COT-5-1-rtype-2/actions/workflows/build.yaml/badge.svg)
```

### Badge de version Docker

```markdown
![Docker Server](https://ghcr-badge.egpl.dev/epitechpge3-2025/g-cpp-500-cot-5-1-rtype-2/rtype-server/latest_tag?color=%2344cc11&ignore=latest&label=server&trim=)
```

### Badge personnalisé

```markdown
![Build Status](https://img.shields.io/badge/build-passing-brightgreen)
![Docker](https://img.shields.io/badge/docker-ready-blue)
![License](https://img.shields.io/badge/license-MIT-green)
```

## 🔔 Notifications

### Slack (optionnel)

Ajoutez ce step à la fin de votre workflow :

```yaml
- name: Slack Notification
  if: always()
  uses: 8398a7/action-slack@v3
  with:
    status: ${{ job.status }}
    text: 'Build completed'
    webhook_url: ${{ secrets.SLACK_WEBHOOK_URL }}
```

### Discord (optionnel)

```yaml
- name: Discord Notification
  if: always()
  uses: sarisia/actions-status-discord@v1
  with:
    webhook: ${{ secrets.DISCORD_WEBHOOK }}
    status: ${{ job.status }}
    title: "R-Type CI/CD"
    description: "Build and deployment completed"
```

### Email (natif GitHub)

GitHub envoie automatiquement des emails en cas :
- ❌ D'échec de workflow
- ✅ De réussite après échec

Pour configurer :
1. **Settings** > **Notifications**
2. Cochez **Actions** sous **Email**

## 🛡️ Sécurité

### Meilleures pratiques

1. **Ne jamais commit de secrets**
   ```bash
   # Vérifier avant de commit
   git diff
   git log -p
   ```

2. **Utiliser .gitignore**
   ```gitignore
   # Secrets
   .env
   *.key
   *.pem
   secrets/
   ```

3. **Rotation des tokens**
   - Changez vos PAT régulièrement (tous les 3-6 mois)
   - Révoquezimmédiatement les tokens exposés

4. **Limiter les permissions**
   - Donnez le minimum de permissions nécessaires
   - Utilisez des tokens à scope limité

### Auditer les accès

```bash
# Voir les workflows récents
gh run list

# Voir les logs d'un workflow
gh run view RUN_ID --log

# Lister les secrets
gh secret list
```

## 🚀 Déploiement

### Automatique sur push

Le CD se déclenche automatiquement quand :
- ✅ Le build réussit
- ✅ Push sur `main` ou `dev`

### Manuel via interface

1. Allez dans **Actions**
2. Sélectionnez **R-Type CI/CD Pipeline**
3. Cliquez sur **Run workflow**
4. Choisissez la branche
5. Cliquez sur **Run workflow**

### Via GitHub CLI

```bash
# Déclencher manuellement
gh workflow run build.yaml

# Avec une branche spécifique
gh workflow run build.yaml --ref dev

# Voir le statut
gh run watch
```

## 📝 Checklist de configuration

Avant votre premier push :

- [ ] GitHub Actions activé
- [ ] Workflow permissions configurées (read/write)
- [ ] Branches protégées configurées
- [ ] `.github/workflows/build.yaml` présent
- [ ] `docker/` contient les Dockerfiles
- [ ] `.dockerignore` présent
- [ ] Secrets configurés (si nécessaires)
- [ ] Status badge ajouté au README

## 🧪 Tester la configuration

### 1. Test local

```bash
# Vérifier que le workflow est valide
gh workflow view build.yaml

# Lister les workflows disponibles
gh workflow list
```

### 2. Premier push

```bash
git add .
git commit -m "ci: configure CI/CD pipeline"
git push origin main
```

### 3. Vérifier le déclenchement

```bash
# Voir les runs en cours
gh run list --workflow=build.yaml

# Suivre un run en temps réel
gh run watch
```

## 🔗 Ressources

- [GitHub Actions Documentation](https://docs.github.com/en/actions)
- [GHCR Documentation](https://docs.github.com/en/packages/working-with-a-github-packages-registry/working-with-the-container-registry)
- [GitHub CLI](https://cli.github.com/)
- [Docker Build Push Action](https://github.com/docker/build-push-action)

## 📧 Support

En cas de problème :

1. Consultez les logs dans **Actions** > Workflow run
2. Vérifiez les permissions dans **Settings**
3. Testez avec `gh workflow view` et `gh run list`
4. Ouvrez une issue sur le repository

---

**Dernière mise à jour** : Novembre 2025
