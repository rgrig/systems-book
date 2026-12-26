# Below the Standard Library
A short book on operating systems, with proofs and measurements.

The programs mentioned in the book are in `code/`.

```
pdflatex -shell-escape main
bibtex main
pdflatex -shell-escape main
pdflatex -shell-escape main
```

If the first command fails with strange errors about `\cref`, then `main.aux` is probably
left over from an older version of LaTeX. Delete it, and try again.
