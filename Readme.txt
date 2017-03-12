==Instalace a preklad==
Program ke svemu prekladu a behu potrebuje freeglut-devel (pripadne freeglut3-dev), lze stahnout normalne z repozitare
Nastaveni programu se meni v souboru "params.h" a je treba novy preklad.

==Nastaveni cyklu==
Pokud chcecte zapnout cyklovani nastavte patricne hodnoty do poli IappCycVal(jakou hodnotu ma mit Iapp) a IappCycTime(po jakou dobu ma tuto hodnotu mit) v params.h

==Ovladani==
Program reaguje na nasledujici klavesy

	p - Prepne program na zobrazeni potencialu
	c - Prepne program na zobrazeni koncentrace
	j - Prepne program na zobrazeni toku J a j
	t - Prepne program na zobrazeni teploty T
	u - Prepne na historii napet
	mezernik - pauzne/pusti vypocet
	s - ulozi aktualni hodnoty koncentraci do adresare "res" (musi existovat)
	Sipka nahoru - Zvysi hodnotu Iapp
	sipka dolu     - Snizi hodnotu Iapp
	Kolecko (zmacknuti) - Prepina graf nad kterym je mys mezi automatickym a rucnim skalovanim
	Kolecko nahoru - Priblizi graf, nad kterym je mys
	Kolecko dolu - Oddali graf, nad kterym je mys
