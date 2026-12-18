# Énigme 3 : Jax et le texte caché

**Auteur : Jonael** · **Support : portail web** · **Solution : DANSEZ**

## Ce que vivent les joueurs
Une page de fausses publicités qui se multiplient quand on les ferme. Jax annonce un mot de passe de désinscription qui fermerait toutes les pubs, mais Jax « ment tout le temps ». Les joueurs doivent trouver le vrai mot de passe de désinscription.

**Solution** : **Ctrl + A** (tout sélectionner) révèle un texte invisible en bas de la page ; ou **F12** (outils du navigateur) puis lecture du **commentaire HTML** : « le mot de passe de désinscription est DANSEZ ». On le tape dans la fenêtre « Désinscription ».

## Comment c'est construit
- Un pied de page (`.jaxfoot`) a **la même couleur que son fond** et reste sélectionnable : invisible à l'œil, mais Ctrl + A le fait apparaître en surbrillance.
- Un **commentaire HTML** est ajouté tout en haut du document pendant l'épreuve (`document.createComment`) : il contient le même mot. Le script de fabrication [`build-portail.mjs`](../../code/portail-web/build-portail.mjs) supprime tous les autres commentaires du code (pour que `Ctrl+U` ne livre rien d'utile).
- Les pubs qui se multiplient sont des fenêtres générées en JavaScript (style Windows 95) ; fermer l'une en fait apparaître d'autres.

## Réglages
`?mots=RIEZ,DANSEZ` change les mots (3 à 9 lettres, sans accents).

## Piste cyber
Une page web contient plus d'informations que ce qu'on voit : code source, commentaires, texte de la même couleur que le fond. Ne jamais mettre de secret dans le code d'une page.
