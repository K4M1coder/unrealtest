# Secrets des agents : 1Password et compte de service (R71, T162)

**État : en place le 2026-12-13.** Compte de service `agents-pc`, coffre `Agents` seul visible, jeton déposé.
À renouveler avant son expiration (90 jours, soit vers le 2027-03-13).

## Règles
- Les agents n’ont que le coffre **Agents**. N’y mettre que ce qu’ils ont le droit de lire.
- Le jeton n’est jamais écrit dans le dépôt, un journal, un message de commit ou une conversation.
- Un secret s’utilise par référence (`op://Agents/élément/champ`) avec `op run` ou `op read` vers le programme qui
  en a besoin ; on ne l’affiche pas.
- Les agents et vérifications lancés par l’usine ne reçoivent pas les variables `OP_*`.

## Mise en place (titulaire, dans son propre terminal PowerShell 7)
1. `winget install 1password-cli`, puis dans l’application 1Password : Paramètres > Développeur > « Intégrer avec
   1Password CLI ». Ouvrir un nouveau terminal.
2. Créer le coffre et le compte de service (les droits ne sont plus modifiables ensuite) :

   ```powershell
   op vault create Agents
   op service-account create "agents-pc" --expires-in 90d --vault "Agents:read_items,write_items"
   ```

   Le jeton s’affiche une seule fois : l’enregistrer dans 1Password (coffre personnel) et le copier.
3. Le déposer, chiffré pour votre session Windows, hors du dépôt. Coller le jeton à l’invite :

   ```powershell
   New-Item -ItemType Directory -Force "$env:LOCALAPPDATA\agent-secrets" | Out-Null
   Read-Host "Jeton" -AsSecureString | Export-Clixml "$env:LOCALAPPDATA\agent-secrets\op-token.xml"
   Set-Clipboard -Value " "
   ```

   Si l’historique du presse-papiers est actif (Win+V), y supprimer le jeton.

## Utilisation par un agent (la variable disparaît avec le processus)

```powershell
$env:OP_SERVICE_ACCOUNT_TOKEN = Import-Clixml "$env:LOCALAPPDATA\agent-secrets\op-token.xml" |
    ConvertFrom-SecureString -AsPlainText
op vault list   # doit ne montrer que « Agents »
```

## Limites
- Tout programme lancé dans la session Windows du titulaire peut déchiffrer le fichier : la protection est le
  contenu du coffre, pas le fichier.
- Comptes individuels et familles : 1 000 requêtes par jour (documentation 1Password). Leur droit de créer un
  compte de service n’est pas précisé par la documentation consultée.
- La signature des commits reste faite par l’application 1Password : un compte de service ne la remplace pas.
