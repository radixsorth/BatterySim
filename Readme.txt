==Instalace a preklad==
Program ke svemu prekladu a behu potrebuje freeglut-devel (pripadne freeglut3-dev), lze stahnout normalne z repozitare
Nastaveni programu se meni v souboru "params.h" a je treba novy preklad.

==Preklad==
Program se preklada prilozenym makefilem s nasledujicim vysledkem

make console  = Vytvori konzolovou verzi programu bez zavislosti na glutu a OpenGL
make gui      = Vytvori standardni grafickou verzi programu
make          = Vytvori obe verze
make clean    = Odstrani obe verze

==Nastaveni cyklu==
Pokud chcecte zapnout cyklovani nastavte patricne hodnoty do poli IappCycVal(jakou hodnotu ma mit Iapp) a IappCycTime(po jakou dobu ma tuto hodnotu mit) v params.h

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
	j - Prepne program na zobrazeni toku J a j
	t - Prepne program na zobrazeni teploty T
	u - Prepne na historii napet
	mezernik - pauzne/pusti vypocet
	s - ulozi aktualni stav do adresare saves
	l - zobrazi seznam ulozenych stavu. Nacteni se provede kliknutim na dany save
	d - udela dump dat z poslednich tri casovych hladin posledni ulozi do /dump1 ostatni dve do /dump2 a /dump3
	Sipka nahoru - Zvysi hodnotu Iapp
	sipka dolu     - Snizi hodnotu Iapp
	Kolecko (zmacknuti) - Prepina graf nad kterym je mys mezi automatickym a rucnim skalovanim
	Kolecko nahoru - Priblizi graf, nad kterym je mys
	Kolecko dolu - Oddali graf, nad kterym je mys



==TODO==
-dumpy zmenit na broken, lastSuccC, lastSuccI
-u vektoru neukladat vzdy x, naopak udelat, aby se ukladaly spravna xka
-mozna umoznit nacitani jinak dlouhych vektoru