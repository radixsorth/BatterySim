==Instalace a preklad==
Program ke svemu prekladu a behu potrebuje freeglut-devel (pripadne freeglut3-dev), lze stahnout normalne z repozitare
Nastaveni programu se meni v souboru "params.h" a je treba novy preklad.

==Preklad==
Program se preklada prilozenym makefilem s nasledujicim vysledkem

make console  = Vytvori konzolovou verzi programu bez zavislosti na glutu a OpenGL
make gui      = Vytvori standardni grafickou verzi programu
make          = Vytvori obe verze
make clean    = Odstrani obe verze

==Nastaveni cyklu Iapp==
Cyklus se nastavuje pomoci zmeny poli 'IappCycVal' a 'IappCycTime' v params.h
	IappCycVal - urcuje jednotlive Iapp, ktere se maji aplikovat
	IappCycTime - musi mit stejnou delku jako IappCycVal a pro kazdy Iapp urcuje jak dlouho se ma pouzivat
Pokud je treba pouze konstatni Iapp, dejte to pole IappCycVal pouze jednu hodnotu (pole IappCycTime muze byt prazdne, nebo obsahovat cokoliv).

==Parametry prikazove radky==
Obe verze prijmaji nekolik parametru
-s intSekundy  = Program bude automaticky vytvarat save kazdych intSekundy sekund
-c cestaKSouboru = Program nacte ze zadaneho souboru informace o tom, jak ma cyklicky menit IApp, soubor by se mel skladat z radku ve formatu "doubleHodnotaIApp	doubleCasPoKteryMaPlatit"
cestaKAdresari = Cesta by mela vest k adresari, kde je ulozeny stav programu, ten bude pri startu nacten a program bude pokracovat z nej

Priklad: ./battery_sim_console -s 3 saves/time_3.000050

==Ovladani==
Program reaguje na nasledujici klavesy

	p - Prepne program na zobrazeni potencialu
	c - Prepne program na zobrazeni koncentrace
	h - Prepne program na zobrazeni historie koncentrace v elektrolytu
	j - Prepne program na zobrazeni toku J a j
	t - Prepne program na zobrazeni teploty T
	u - Prepne na historii napet
	mezernik - pauzne/pusti vypocet
	s - ulozi aktualni stav do adresare saves
	l - zobrazi seznam ulozenych stavu. Nacteni se provede kliknutim na dany save
	d - udela dump dat z poslednich tri casovych hladin posledni ulozi do /dump1 ostatni dve do /dump2 a /dump3
	i - vypne/zapne cyklovani Iapp (pokud je v params.h zadan opravdu cyklus)
	Sipka nahoru - Zvysi hodnotu Iapp
	sipka dolu     - Snizi hodnotu Iapp
	Kolecko (zmacknuti) - Prepina graf nad kterym je mys mezi automatickym a rucnim skalovanim
	Kolecko nahoru - Priblizi graf, nad kterym je mys
	Kolecko dolu - Oddali graf, nad kterym je mys



==ChangeLog==
19.5 - Zapnuta simulace teploty. Pridano ukladani/nacitani aktualniho IApp cyklu a pozice v nem. Pridan scrollbar v Load sekci, takze je mozne zobrazit vetsi mnozsti savu
24.5 - Zaveden VectorX, ktery si krom y-hodnot pamatuje i sve x-ove rozmezi, diky tomu jsou od ted spravna data v x-soupci v ulozenych datech. Opravena chyba v ukladani, kdy male doubly se zaokrouhlily na nulu.
30.5 - Pridana podpora multigrafu (graf s vice hodnotami), pouzit k zobrazovani historie koncetrace v elektrolytu(h)  a teploty(t), opravena chyba pri ukladani cyklu
01.6 - Zvyraznovani konkretnich hodnot v multigrafu historie (pri najeti mysi na dane tlacitko), moznost exportu vybranych casovych hladin, pro zpracovani v jinem programu, behem cyklu neni mozno menit Iapp, cyklovani Iapp se da vypnout(i)
	
==TODO==
-Zobrazovani vyvoje v case - zvyraznovat osy, nad kterymi je mys
-udelat strukturu pro NotifyBox (vyskakovaci okenko s textem, co po chvili zmizi) - pro zpravy o ulozeni, exportu, apod.
-dumpy zmenit na broken, lastSuccC, lastSuccI
-mozna umoznit nacitani jinak dlouhych vektoru