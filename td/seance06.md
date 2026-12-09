# TD 6 — Copies, fonctions de transfert

Jusqu'ici, un montage ne se copie pas : il possède ses composants à travers des
`unique_ptr`. On va apprendre à le copier, en vérifiant avec un compteur que
chaque composant est bien dupliqué. On écrira ensuite une classe de polynômes,
avec ses opérateurs, pour décrire un filtre par sa fonction de transfert.
Reprenez votre code du TD 5 ou `checkpoints/s05`.

## 1. Compter les composants (15 min)

On veut savoir combien d'objets `Component` existent à un instant donné. Ce
nombre ne dépend d'aucun composant en particulier : on le range dans un champ
`static`, partagé par toute la classe.

Dans `Component`, ajoutez :

```cpp
public:
    static int live_count();

private:
    static int live_count_;
```

Un champ `static` se définit une seule fois, dans `component.cpp` :

```cpp
int Component::live_count_ = 0;
```

Le constructeur de `Component` incrémente le compteur, son destructeur le
décrémente. Le destructeur `virtual ~Component() = default;` du TD 2 devient
donc un vrai destructeur : déclarez-le dans le `.hpp` et écrivez-le dans le
`.cpp`.

> [!TIP]
> Une méthode `static` s'appelle sans objet : `Component::live_count()`.
> Elle n'a pas de `this` et n'accède qu'aux membres `static` de la classe.

Où placer l'incrémentation pour qu'un composant au nom vide, refusé par le
constructeur, ne soit pas compté ?

Vérifiez avec des `assert` :

- dans un bloc, après la création d'une série de deux résistances, le compteur a
  augmenté de 3 ;
- à la fin du bloc, il a retrouvé sa valeur de départ ;
- il ne change pas quand on tente de construire une résistance de −1000 Ω.

Dans ce dernier cas, la partie `Component` de la résistance a été construite
avant que le constructeur de `Resistor` lance l'exception. Pourquoi le compteur
reste-t-il juste ?

Pourquoi `live_count_` est-il privé ?

## 2. Copier un circuit (55 min)

### Copie interdite

Dans `main`, construisez une série `filter` contenant R1 = 1 kΩ et C1 = 100 nF,
puis essayez de la copier :

```cpp
Series copy = filter;
```

Le compilateur affiche une cinquantaine de lignes, presque toutes dans les
fichiers de la bibliothèque standard. Cherchez celles qui contiennent `error:`,
et la ligne de votre `series.hpp` indiquée par `required from here`. Vous devez
trouver :

```text
error: use of deleted function ‘std::unique_ptr<_Tp, _Dp>::unique_ptr(const std::unique_ptr<_Tp, _Dp>&) [with _Tp = circuit::Component; _Dp = std::default_delete<circuit::Component>]’
```

Le compilateur génère un constructeur de copie qui copie chaque champ. Pourquoi
ne peut-il pas copier `components_` ? Que devrait faire une copie de `filter` ?

### Copier un composant sans connaître son type

Pour copier la série, il faut copier chacun de ses composants. Mais la série ne
connaît que des `Component` : impossible d'écrire `new Resistor(...)` sans
savoir qu'il s'agit d'une résistance. On demande donc à chaque composant de se
copier lui-même. Ajoutez à `Component` :

```cpp
virtual std::unique_ptr<Component> clone() const = 0;
```

Dans `Resistor`, `Capacitor` et `Inductor`, `clone` renvoie une copie de l'objet :

```cpp
std::unique_ptr<Component> Resistor::clone() const {
    return std::make_unique<Resistor>(*this);
}
```

Quel constructeur de `Resistor` est appelé ici ? Qui l'a écrit ?

### Le constructeur de copie de la série

Déclarez dans `Series` un constructeur de copie :

```cpp
Series(const Series& other);
```

Il copie la partie `Component` de `other`, puis ajoute à `components_` un clone
de chacun des composants de `other`. Écrivez aussi `Series::clone`.

> [!TIP]
> Comme tout constructeur d'une classe fille, il construit d'abord sa classe
> mère, dans la liste d'initialisation : `Series::Series(const Series& other) : Component(other)`.
> Sans cela, le compilateur cherche un constructeur sans argument et signale
> `no matching function for call to ‘circuit::Component::Component()’`.

Faites de même pour `Parallel`. Que se passerait-il, pour le code qui crée des
`Parallel`, si elle n'avait pas de `clone` ?

Vérifiez qu'ajouter un composant à `copy` ne modifie pas `filter` : comparez
leurs descriptions et leurs impédances.

### Le compteur est faux

Au début de `main`, ajoutez :

```cpp
std::cout << "début : " << Component::live_count() << '\n';
{
    Series filter("S1");
    filter.add(std::make_unique<Resistor>("R1", 1000.0));
    filter.add(std::make_unique<Capacitor>("C1", 100e-9));
    std::cout << "filtre : " << Component::live_count() << '\n';
    {
        Series copy = filter;
        std::cout << "filtre et copie : " << Component::live_count() << '\n';
    }
    std::cout << "copie détruite : " << Component::live_count() << '\n';
}
std::cout << "fin : " << Component::live_count() << '\n';
```

Quelles valeurs attendez-vous ? Vous devriez obtenir 0, 3, 3, 0 et −3 : les
copies sont détruites, mais elles n'ont pas été comptées.

Quels constructeurs construisent la partie `Component` de `copy` et de ses
composants ? Lesquels avez-vous écrits ?

Écrivez le constructeur de copie de `Component`, qui copie le nom et incrémente
le compteur. Relancez : vous devez obtenir 0, 3, 6, 3 et 0.

Utilisez le débogueur pour suivre ces copies. Dans VS Code, avec CMake Tools,
cliquez à gauche du numéro de la ligne `++live_count_;` du constructeur de copie
de `Component` pour y placer un point d'arrêt, puis lancez la commande
**CMake: Debug** (Ctrl+Maj+P). Le programme s'arrête à chaque passage ; le
panneau *Call Stack* montre la suite d'appels qui y a mené, et F5 reprend
l'exécution. Lors de la copie de R1, par quelles fonctions passe le programme ?
Où se trouve le constructeur de copie de `Resistor` ?

> [!TIP]
> Sans VS Code, le même travail se fait dans le terminal avec `gdb` :
>
> ```bash
> gdb ./build/td06
> (gdb) break component.cpp:18
> (gdb) run
> (gdb) backtrace
> (gdb) continue
> ```
>
> Remplacez 18 par le numéro de la ligne voulue.

Vous avez écrit le destructeur de `Component` à l'exercice 1 parce qu'il devait
faire autre chose que détruire les champs. Le constructeur de copie généré
n'en savait rien. C'est la **règle de trois** : une classe qui a besoin d'un
destructeur écrit à la main a généralement aussi besoin d'un constructeur de
copie et d'un opérateur d'affectation écrits à la main, ou supprimés.

### L'affectation

`copy = filter;` remplace le contenu de `copy`, qui existe déjà, par une copie
de `filter`. C'est l'opérateur d'affectation par copie :

```cpp
Series& operator=(const Series& other);
```

Il copie la partie `Component` (le nom est un champ privé de `Component` : appelez
`Component::operator=(other);`), vide `components_`, puis y ajoute un clone de
chaque composant de `other`. Il renvoie `*this`.

Compilez avec GCC. Il affiche :

```text
warning: implicitly-declared ‘constexpr circuit::Component& circuit::Component::operator=(const circuit::Component&)’ is deprecated [-Wdeprecated-copy]
note: because ‘circuit::Component’ has user-provided ‘circuit::Component::Component(const circuit::Component&)’
```

Ajoutez dans `Component` la déclaration :

```cpp
Component& operator=(const Component& other) = default;
```

`= default` demande au compilateur la version générée. Pourquoi convient-elle
pour l'affectation, alors que le constructeur de copie généré ne convenait pas ?

> [!TIP]
> Comme le constructeur `Component(std::string name)`, le constructeur de copie
> et l'affectation de `Component` ne servent qu'aux classes filles : ils peuvent
> être `protected`.

Testez l'affectation entre deux séries différentes : après `other = filter;`,
`other` doit avoir la même description que `filter`.

Testez ensuite l'affectation d'une série à elle-même. On l'écrit rarement
directement, mais elle arrive à travers une référence :

```cpp
const Series& same = filter;
filter = same;
std::cout << filter.description() << '\n';
std::cout << filter.impedance(1000.0) << '\n';
```

Que se passe-t-il ? Corrigez l'opérateur pour qu'il ne fasse rien quand
`&other == this`. Faites de même pour `Parallel`.

## 3. Afficher un composant (10 min)

On voudrait écrire `std::cout << filter`. Pour un objet, `std::cout << filter`
appelle une fonction `operator<<(std::cout, filter)`. Déclarez dans
`component.hpp`, après la classe :

```cpp
std::ostream& operator<<(std::ostream& output, const Component& component);
```

Elle écrit `component.description()` dans `output` et renvoie `output`.

Pourquoi ne peut-elle pas être une méthode de `Component` ? Pourquoi doit-elle
renvoyer le flux ? Essayez `std::cout << filter << '\n';` avec une version
qui renvoie `void`.

Passez-lui une `Series` : quelle description s'affiche, et pourquoi ?

## 4. Un polynôme (35 min)

Une fonction de transfert de filtre s'écrit comme un quotient de deux
polynômes en $s = j\omega = 2\pi j f$. Par exemple, pour le passe-bas RC du TD 5 :

$$
H = \frac{Z_C}{R + Z_C} = \frac{1/(Cs)}{R + 1/(Cs)} = \frac{1}{1 + RCs}
$$

Créez une classe `Polynomial` (fichiers `polynomial.hpp` et `polynomial.cpp`).
Elle range ses coefficients dans un `std::vector<double>`, du terme constant au
terme de plus haut degré : `{1.0, 2.0, 3.0}` représente $1 + 2s + 3s^2$.

```cpp
Polynomial(std::vector<double> coefficients);
std::size_t degree() const;
std::complex<double> evaluate(std::complex<double> s) const;
```

Le constructeur refuse un vecteur vide. Il retire aussi les zéros en fin de
vecteur, en gardant au moins un coefficient : `{1.0, 2.0, 0.0}` est de degré 1,
et `{0.0, 0.0}` devient `{0.0}`, le polynôme nul.

> [!TIP]
> Pour évaluer, on part du coefficient de plus haut degré (schéma de Horner) :
> $1 + 2s + 3s^2 = 1 + s\,(2 + s\,(3))$. Partez d'un résultat nul, et pour chaque
> coefficient en descendant, multipliez le résultat par $s$ puis ajoutez le
> coefficient. Attention à la boucle : avec un `std::size_t`, `i >= 0` est
> toujours vrai.

Vérifiez que $1 + 2s + 3s^2$ vaut 17 en $s = 2$ et $-2 + 2j$ en $s = j$.

Faut-il écrire un constructeur de copie pour `Polynomial` ? Pourquoi ?

### Les opérateurs

Ajoutez :

- `double operator[](std::size_t power) const`, qui renvoie le coefficient de
  $s^{power}$, et 0 au-delà du degré ;
- `bool operator==(const Polynomial& other) const` ;
- les fonctions (hors de la classe) `operator+` et `operator*`, qui reçoivent
  deux `const Polynomial&` et renvoient un nouveau `Polynomial` ;
- `operator<<`, qui affiche `1 + 0.0001 s + 1e-09 s^2` pour
  `Polynomial({1.0, 1e-4, 1e-9})`, en sautant les coefficients nuls, et `0`
  pour le polynôme nul.

> [!TIP]
> Le coefficient de $s^k$ dans un produit est la somme des $a_i b_j$ pour
> $i + j = k$. Le produit de deux polynômes de degrés $m$ et $n$ est de degré
> $m + n$.

Vérifiez que $(1 + s)(1 + s)$ est égal à `Polynomial({1.0, 2.0, 1.0})`, et que
$(1 + 2s) + (-2s)$ est de degré 0. Affichez ces résultats.

`operator+` et `operator*` n'ont besoin que de `degree()` et de `operator[]`.
Ont-elles besoin d'accéder aux champs privés ?

En C++20, `p != q` compile alors que vous n'avez écrit que `==`. Vérifiez-le.

Pourquoi n'y a-t-il pas de version non `const` de `operator[]`, qui permettrait
d'écrire `p[2] = 0.0;` ? Quelle propriété de la classe pourrait-elle casser ?

## 5. Fonctions de transfert rationnelles (30 min)

Créez une classe `RationalFunction`, dérivée de `TransferFunction`, qui contient
deux `Polynomial` : le numérateur $N$ et le dénominateur $D$.

```cpp
RationalFunction(Polynomial numerator, Polynomial denominator);
const Polynomial& numerator() const;
const Polynomial& denominator() const;
```

Le constructeur refuse un dénominateur nul. `response(f)` calcule $N(s)/D(s)$
pour $s = 2\pi j f$ ; comme les composants, elle refuse une fréquence négative
ou nulle.

### Des filtres par leur nom

Ajoutez deux fonctions `static`, qui construisent les filtres du TD 4 et du TD 5 :

```cpp
static RationalFunction rc(RcFilterKind kind, double resistance_ohm, double capacitance_farad);
static RationalFunction rlc(RlcFilterKind kind, double resistance_ohm, double inductance_henry,
                            double capacitance_farad);
```

Le passe-bas RC vaut $1/(1 + RCs)$. Retrouvez le passe-haut à partir de la
formule du pont diviseur.

Pour un circuit RLC série, $D(s) = 1 + RCs + LCs^2$, et le numérateur dépend des
bornes où l'on prend la sortie :

| Sortie aux bornes de | Filtre | $N(s)$ |
|---|---|---|
| C | passe-bas | $1$ |
| L | passe-haut | $LCs^2$ |
| R | passe-bande | $RCs$ |
| L et C | coupe-bande | $1 + LCs^2$ |

Ajoutez dans `filter_kind.hpp` :

```cpp
enum class RlcFilterKind { LowPass, HighPass, BandPass, BandStop };
```

Comme au TD 4, choisissez le numérateur avec un `switch`. Refusez les valeurs
de composants négatives ou nulles.

Pourquoi `rc` et `rlc` doivent-elles être `static` ?

### Vérifier

On a maintenant deux façons de construire le même filtre. Avec R = 1 kΩ et
C = 100 nF, vérifiez que `RationalFunction::rc` donne la même réponse que le
`VoltageDivider` du TD 5, pour les deux types de filtres, à 10 Hz, à $f_c$ et à
100 kHz. Affichez le numérateur et le dénominateur du passe-bas : vous devez
lire `1` et `1 + 0.0001 s`.

Avec R = 100 Ω, L = 10 mH et C = 100 nF, construisez le passe-bas RLC des deux
façons : en amont du pont, une série de R et L ; en aval, C. Comparez les
réponses.

La fréquence de résonance vaut :

$$
f_0 = \frac{1}{2\pi\sqrt{LC}} \approx 5033\text{ Hz}
$$

À $f_0$, le passe-bande doit donner 1. Que donne le passe-bas ?

Tracez les quatre filtres RLC de 100 Hz à 100 kHz avec `save_bode_png`. Vous
devriez observer :

- pour le passe-bas, un gain de +10 dB à $f_0$, puis une baisse de 40 dB par
  décade ;
- pour le passe-bande, un maximum de 0 dB à $f_0$, avec une phase nulle.

![Diagramme de Bode du passe-bas RLC](images/td6_rlc_low_pass.png)

## Pour aller plus loin

### Copier un pont diviseur

`VoltageDivider` possède deux composants et ne se copie pas. Écrivez son
constructeur de copie et son opérateur d'affectation. Vérifiez avec
`Component::live_count()` que les composants sont bien dupliqués.

### Mettre deux filtres en cascade

Deux filtres séparés par un montage suiveur, qui n'absorbe aucun courant, ont
pour fonction de transfert le produit des deux. Écrivez `operator*` pour deux
`RationalFunction`.

Mettez deux passe-bas RC identiques en cascade : à $f_c$, vous devez obtenir
−6,02 dB et −90°. De combien le gain baisse-t-il par décade au-delà ?

Pourquoi faut-il un suiveur entre les deux filtres ? Pensez à l'extension
« Brancher une charge » du TD 5.

### Une comparaison générée

Remplacez votre `operator==` par :

```cpp
bool operator==(const Polynomial& other) const = default;
```

Le compilateur compare alors les champs un par un. Le résultat est-il le même
que le vôtre ? Le serait-il si le constructeur ne retirait pas les zéros de fin ?

### Un affichage plus lisible

Améliorez `operator<<` pour afficher `1 + 2 s + s^2` plutôt que
`1 + 2 s + 1 s^2`, et `1 - 2 s` plutôt que `1 + -2 s`.

### Déplacer une série

Après avoir écrit le constructeur de copie de `Series`, essayez :

```cpp
Series moved = std::move(filter);
```

Que contient `filter` ensuite ? Combien de composants existent ? Cherchez
« rule of five » dans la
[documentation](https://en.cppreference.com/cpp/language/rule_of_three) pour
l'expliquer.

### Une valeur par défaut

Donnez au paramètre `count` de `sample_bode` la valeur 200 par défaut, pour
pouvoir l'omettre à l'appel. Répétez ensuite cette valeur dans la définition, dans
`bode.cpp` : que dit le compilateur ?
