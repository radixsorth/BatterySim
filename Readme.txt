==Instalace a preklad==
Program ke svemu prekladu a behu potrebuje freeglut-devel (pripadne freeglut3-dev), lze stahnout normalne z repozitare
Nastaveni programu se meni v souboru "params.h" a je treba novy preklad.

==Preklad==
Program se preklada prilozenym makefilem s nasledujicim vysledkem

make console  = Vytvori konzolovou verzi programu bez zavislosti na glutu a OpenGL
make gui      = Vytvori standardni grafickou verzi programu
make          = Vytvori obe verze
make clean    = Odstrani obe verze

==Nastaveni cyklovani==
Typ cyklu se nastavuje pomoci nasledujicich hodnot v params.h
	CycleType - moznosti jsou 0 - zadny, 1 - nabijeni/vybijeni 2.5 - 3.5V, 2 - pouzije se soubr cycle.txt
	FileCycleCoef - funguje pouze pro CycleType = 2 (ze souboru) vynasobi vstupni data touto konstantou
	DefaultIapp - funguje pouze pro CycleType = 0 (zadny), misto cyklovani se pouzije tato hodnota Iapp
	
Momentalne by v aplikaci melo byt nastavan CycleType na 2 takze se cykluje podle souboru "cycle.txt", ktery jsme dostali z Honeywellu, byla to nich nicmene pridana nabijeci faze.
Puvodni cyklus (bez nabijeni) je k dispozici v souboru "cycleNoCharging.txt".
	
==Nastaveni poctu a stavu clanku==
Se provadi pomoci nasledujicich hodnot v params.h
	NumOfBatteries - Pocet clanku, ktery se pouzit
	BatteryInitialStates[] - Pole obsahujici hodnoty SOH pro jednotlive clanky (napr {0.8, 1} pro 2 clanky, kde prvni ma 80% SOH), pokud je kratsi nez pocet clanku, zbyle clanky budou nastaveny na 100% SOH

==Vysledky==
Vysledky jsou umisteny v podadresari "res", tento adresar se pri novem spusteni vzdy vymaze. Je zde predevsim
	res/U_hist.txt - [V] Prubeh napeti na baterii v case
	res/I_hist.txt - [A] Prubeh proudu skrz celou baterii v case
Dale pak veliciny pro jednotlive clanky ty jsou v podadresarich "b<CisloClanku>", napriklad "b0", jde o:
	res/b0/U.txt - [V] Prubeh napeti (mel by byt pro vsechny clanky stejny)
	res/b0/I.txt - [A] Prubeh proudu
	res/b0/iapp.txt - [A/m^2] Prubeh iapp (proud na plochu)
	res/b0/Temp.txt - [K] Prubeh teploty (jde o prumernou teplotu daneho clanku)
	res/b0/outerCharge - [Ah] Prubeh povrchoveho naboje na anode (jde o prumer hodnot koncentrace lithia z vrchni poloviny naseho modelu Li kulicky prevedenou na Ah) 
	res/b0/innerCharge - [Ah] Prubeh vnitrniho naboje na anode (jde o prumer hodnot koncentrace lithia ze spodni poloviny naseho modelu Li kulicky prevedenou na Ah) 
	res/b0/PFilmAvg - [mol] Prubeh tlousky parazitickeho filmu (SEI vrstvy) na anode
	res/b0/liIons1 - [mol] Prubeh mnozstvi Li iontu na katode
	res/b0/liIons3 - [mol] Prubeh mnozstvi Li iontu na anode
	res/b0/liIonsE - [mol] Prubeh mnozstvi Li iontu v elektrolytu
	res/b0/liIonsS - [mol] Prubeh mnozstvi Li v katode a anode dohromady
	res/b0/liIons - [mol] Prubeh celkoveho mnozstvi Li iontu
	
==OCV Krivka==
Je dana funkci Solution::U (paramFunctions.h) pocita se na zaklade hodnoty theta = AktualniMnozstviLiNaPovrchu/MaximalniMnozstvniLiNaPovrchu.
	- Na katode je to po castech linearni funkce mezi body [0,4],[0.05,3.45],[0.25, 3.44], [0.3,3.4], [0.6,3.4], [0.9,33], [1,2.4] ([theta, U])
	- Na anode je dana vztahem U = 0.15 - 0.10*theta + 0.00778/theta
	
==Ovladani GUI verze==
Program reaguje na nasledujici klavesy

	p - Prepne program na zobrazeni potencialu
	c - Prepne program na zobrazeni koncentrace
	h - Prepne program na zobrazeni historie koncentrace v elektrolytu
	j - Prepne program na zobrazeni toku J a j
	t - Prepne program na zobrazeni teploty T
	u - Prepne na historii napet
	mezernik - pauzne/pusti vypocet
	d - udela dump dat z poslednich tri casovych hladin posledni ulozi do /dump1 ostatni dve do /dump2 a /dump3
	i - vypne/zapne cyklovani Iapp (pokud je v params.h zadan opravdu cyklus)
	Sipka nahoru - Zvysi hodnotu Iapp (pokud neni zapnuto cyklovani)
	sipka dolu     - Snizi hodnotu Iapp (pokud neni zapnuto cyklovani)
	Sipka vpravo - Zobrazi dalsi clanek
	Sipka vlevo - Zobrazi predchozi clanek
	Kolecko (zmacknuti) - Prepina graf nad kterym je mys mezi automatickym a rucnim skalovanim
	Kolecko nahoru - Priblizi graf, nad kterym je mys
	Kolecko dolu - Oddali graf, nad kterym je mys