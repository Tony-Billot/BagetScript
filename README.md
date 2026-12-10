# 🥖 BagetScript (.bgt)

BagetScript is a simple interpreted programming language written in C++.  
It is designed to make learning programming and algorithms easier through a clean, French-inspired syntax.

The goal is not performance or production use, but education: helping beginners focus on logic rather than complex syntax.

---

## ✨ Philosophy

BagetScript aims to make code more readable for French speakers by using natural language keywords:

- `si` instead of `if`
- `sinon` instead of `else`
- `tant que` instead of `while`
- `afficher` instead of `print`
- `nombre`, `texte`, `booléen` for types

---

## 📜 Example

```bgt
dictionnaire prix = {"baguette": 1, "croissant": 2, "pain au chocolat": 2};
liste commande = ["baguette", "croissant", "croissant", "pain au chocolat"];

fonction total(liste articles) {
    nombre somme = 0;
    pour (article dans articles) {
        somme = somme + prix.obtenir(article);
    }
    retourner somme;
}

fonction fibonacci(nombre n) {
    si (n < 2) {
        retourner n;
    }
    retourner fibonacci(n - 1) + fibonacci(n - 2);
}

afficher("Articles : " + commande.taille());
afficher("Total : " + total(commande) + " €");

si (total(commande) > 5) {
    afficher("Un croissant offert !");
} sinon {
    afficher("Merci, à bientôt !");
}

pour (i allant de 0 à 8) {
    afficher("fibonacci(" + i + ") = " + fibonacci(i));
}

nombre fournees = 3;
tant que (fournees > 0) {
    afficher("Fournée en cours... encore " + fournees);
    fournees = fournees - 1;
}


Articles : 4
Total : 7 €
Un croissant offert !
fibonacci(0) = 0
fibonacci(1) = 1
...
fibonacci(7) = 13
Fournée en cours... encore 3
Fournée en cours... encore 2
Fournée en cours... encore 1
```

## 🧩 VS Code extension
A VS Code extension is included in the `vscode-extension` folder. It recognizes `.bgt` files, adds syntax highlighting and provides snippets (type `afficher`, `nombre` or `texte`, then press Tab).

### Installation

1. Download or clone this repository.
2. Copy the `bagetscript-vscode-extension` folder into your VS Code extensions folder, and rename it `bagetscript`:
   - **Windows:** `C:\Users\<your name>\.vscode\extensions\`
   - **macOS / Linux:** `~/.vscode/extensions/`
3. Restart VS Code.

Open any `.bgt` file: "BagetScript" should appear in the bottom-right corner of VS Code.
