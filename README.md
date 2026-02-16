## Tema 4. Client web. Comunicatie cu REST API.

Aceasta este rezolvarea temei mele. Pentru inceput, am luat fisierele de la laboratorul 9 si, pe langa inlocuirea makefile-ului cu cel de la checker, am adaugat 2 fisiere: client_commands.c si client_commands.h. Acestea contin implementarea comenzilor pentru clientul web. In client.c am inclus fisierele de header corespunzatoare pentru a putea folosi comenzile definite in client_commands.c, iar in request.c (respectiv requests.h) am adaugat cele 2 functii lipsa pentru finisarea temei (delete si put).


### requests.h
- aici am adaugat cele 2 functii lipsa pentru a putea face request-uri de tip delete si put. Acestea sunt implementate in requests.c

### requests.c
- am implementat cele 2 functii lipsa pentru a putea face request-uri de tip delete si put
- le-am implementat dupa modelul functiilor de get si post
- in delete_request, am adaugat un header care contine metoda de request (DELETE), iar in put_request am adaugat un header care contine metoda de request (PUT) si un body care contine datele pe care le trimit serverului in functie de ce se cere (token jwt, cookies, etc)

### client_commands.h
- aici am doar headerele functiilor implementate de mine in client_commands.c, fiecare avand nume sugestive pentru a intelege mai usor ce face fiecare functie

### client_commands.c
#### FUNCTII:
`get_status_code`  
    Functia extrage codul de status HTTP din raspunsul serverului, pentru a verifica succesul sau esecul unei operatii

`handle_admin_login`  
    Functia permite autentificarea ca admin, citeste username si parola, trimite request POST la server si salveaza cookie-ul de sesiune daca autentificarea reuseste

`add_user_handler`  
    Functia adauga un utilizator nou (doar daca esti autentificat ca admin), trimite datele utilizatorului prin POST si afiseaza rezultatul

`get_users_handler`  
    Functia afiseaza lista tuturor utilizatorilor existenti (doar pentru admin), preia si afiseaza utilizatorii din raspunsul JSON

`delete_user_handler`  
    Functia sterge un utilizator dupa username (doar pentru admin), trimite request DELETE si afiseaza rezultatul

`logout_admin_handler`  
    Functia delogheaza adminul curent, sterge cookie-ul si trimite request de logout la server

`handle_user_login`  
    Functia permite autentificarea ca utilizator obisnuit, pe baza unui admin existent, salveaza cookie-ul daca autentificarea reuseste

`handle_user_logout`  
    Functia delogheaza utilizatorul curent, sterge cookie-ul si token-ul JWT si trimite request de logout

`handle_get_access`  
    Functia obtine token-ul JWT pentru acces la resurse protejate (ex: filme), daca utilizatorul este autentificat

`handle_add_movie`  
    Functia adauga un film nou in baza de date, daca utilizatorul are token JWT valid, trimite detaliile filmului catre server

`handle_get_movies`  
    Functia afiseaza lista tuturor filmelor disponibile, daca utilizatorul are token JWT valid

`handle_get_movie`  
    Functia afiseaza detalii despre un film specific, identificat prin ID, daca utilizatorul are token JWT valid

`handle_update_movie`  
    Functia actualizeaza detaliile unui film existent, identificat prin ID, daca utilizatorul are token JWT valid

`handle_delete_movie`  
    Functia sterge un film din baza de date, identificat prin ID, daca utilizatorul are token JWT valid

`handle_add_collection`  
    Functia creeaza o colectie noua de filme si permite adaugarea mai multor filme in acea colectie, daca utilizatorul are token JWT valid

`handle_get_collections`  
    Functia afiseaza lista tuturor colectiilor de filme disponibile, daca utilizatorul are token JWT valid

`handle_get_collection`  
    Functia afiseaza detalii despre o colectie specifica, inclusiv lista filmelor din acea colectie, daca utilizatorul are token JWT valid

`handle_delete_collection`  
    Functia sterge o colectie de filme, identificata prin ID, daca utilizatorul are token JWT valid

`handle_add_movie_to_collection`  
    Functia adauga un film existent intr-o colectie, daca utilizatorul are token JWT valid

`handle_delete_movie_from_collection`  
    Functia sterge un film dintr-o colectie, daca utilizatorul are token JWT valid

## Logica implementarii

Pentru fiecare comanda, logica generala urmata in functii este urmatoarea:

1. **Citirea datelor de la utilizator**  
   Functia afiseaza mesaje in consola pentru a solicita datele necesare (de exemplu: username, parola, nume film, ID, etc). Datele sunt citite de la tastatura, iar la final se elimina caracterul de newline pentru a obtine un sir corect.

2. **Construirea obiectului JSON (daca este necesar)**  
   Daca requestul necesita trimiterea unor date in body (de exemplu, pentru adaugare de resurse), se construieste un obiect JSON. Se seteaza campurile necesare in obiectul JSON, apoi acesta este serializat intr-un string.

3. **Construirea requestului HTTP**  
   In functie de tipul operatiei (GET, POST, DELETE, PUT), folosesc functiile ajutatoare (`compute_get_request`, `compute_post_request`, `compute_delete_request` sau `compute_put_requests`) pentru a construi mesajul HTTP. Se adauga headerele necesare (cum ar fi cookie-urile sau tokenurile JWT) si, daca este cazul, body-ul serializat.

4. **Trimiterea requestului la server**  
   Requestul construit este trimis la server prin socket, folosind functia `send_to_server`.

5. **Citirea raspunsului de la server**  
   Se asteapta raspunsul de la server, care este citit complet folosind functia `receive_from_server`. Raspunsul contine atat headerele HTTP, cat si body-ul (de obicei in format JSON).

6. **Procesarea raspunsului**  
   Se extrage codul de status HTTP din raspuns folosind functia `get_status_code` pentru a verifica daca operatia a avut succes. Daca da, se extrag si alte informatii din raspuns (de exemplu, cookie-ul de sesiune, token-ul JWT sau datele returnate in body).

7. **Afisarea rezultatului**  
   In functie de statusul operatiei si de datele primite, functia afiseaza un mesaj corespunzator in consola (de succes sau de eroare). Daca este cazul, afiseaza si datele returnate de server (de exemplu, lista utilizatorilor sau a filmelor).

Acest flux este urmat de toate functiile care interactioneaza cu serverul, cu mici diferente in functie de tipul operatiei si de datele necesare.
