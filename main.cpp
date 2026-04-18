#include <ilcplex/ilocplex.h>

ILOSTLBEGIN

int main() {
    IloEnv env;
    try {
        IloModel model(env);

        //dane
        const int NbMines = 4;
        const int NbYears = 5;

        IloNumArray royalty(env, NbMines, 5.0, 4.0, 4.0, 5.0);//milionów funtów, cena utrzymania kopalni otwartej
        IloNumArray capacity(env, NbMines, 2.0, 2.5, 1.3, 3.0);//× 10^6 ton, maksymalna ilosc surowcow ktore mozna wydobyc z danej kopalni w ciagu roku
        IloNumArray quality(env, NbMines, 1.0, 0.7, 1.5, 0.5);//abstrakcyjna jednostka,jakosc wydobytego surowca z danej kopalni 
        IloNumArray targetQuality(env, NbYears, 0.9, 0.8, 1.2, 0.6, 1.0);//sr.wazona jakosci surowcow,wagi-ilosc surowca, dok³adna jakosc jaka musimy osiagnac w ciagu roku
       

        IloNum price = 10.0;//funtow za tone, wartosc z roku 1
        IloNum discountRate = 0.10;//utrata wartosci pieniadza co rok

        //zmienne decyzyjne
        IloArray<IloNumVarArray> produce(env, NbMines);// ilosc wydobytego surowca z kopalni
        IloArray<IloBoolVarArray> working(env, NbMines);// czy pracujemy w danej kopalni 
        IloArray<IloBoolVarArray> open(env, NbMines);//czy utrzymujemy kopalnie otwarta

        for (int m = 0; m < NbMines; m++) {
            produce[m] = IloNumVarArray(env, NbYears, 0.0, IloInfinity);
            working[m] = IloBoolVarArray(env, NbYears);
            open[m] = IloBoolVarArray(env, NbYears);
        }

        // funkcja celu
        IloExpr objExpr(env);
        for (int y = 0; y < NbYears; y++) {
            IloNum discountFactor = 1.0 / pow(1.0 + discountRate, y);
            IloExpr yearlyProfit(env);
            for (int m = 0; m < NbMines; m++) {
                yearlyProfit += (price * produce[m][y] - royalty[m] * open[m][y]);
            }
            objExpr += discountFactor * yearlyProfit;
        }
        model.add(IloMaximize(env, objExpr));

        // ograniczenia

        for (int y = 0; y < NbYears; y++) {
            // 1. Maksymalnie 3 kopalnie pracuj¹ w roku
            IloExpr totalWorking(env);
            for (int m = 0; m < NbMines; m++) {
                totalWorking += working[m][y];
            }
            model.add(totalWorking <= 3);

            // 2. Osi¹gniecie równo okreœlonej dok³adnosci w danym roku
            IloExpr qualitySum(env);
            IloExpr totalProduce(env);
            for (int m = 0; m < NbMines; m++) {
                qualitySum += quality[m] * produce[m][y];
                totalProduce += produce[m][y];
            }
            model.add(qualitySum == targetQuality[y] * totalProduce);
        }

        for (int m = 0; m < NbMines; m++) {
            for (int y = 0; y < NbYears; y++) {
                // 3. Wydobycie <= Pojemnoœæ * Czy pracuje
                model.add(produce[m][y] <= capacity[m] * working[m][y]);

                // 4. Jeœli pracuje, musi byæ op³acona
                model.add(working[m][y] <= open[m][y]);

                // 5. Jeœli raz zamkniêta, pozostaje zamkniêta
                if (y > 0) {
                    model.add(open[m][y] <= open[m][y - 1]);
                }
            }
        }

        // rozwiazanie
        IloCplex cplex(model);
        if (cplex.solve()) {
            cout << "\nStatus: " << cplex.getStatus() << endl;
            cout << "Zysk calkowity: " << cplex.getObjValue() << " milionow funtow" << endl;

            cout << "\nRAPORT WYDOBYCIA" << endl;
            for (int m = 0; m < NbMines; m++) {
                cout <<setprecision(2)<< "Kopalnia " << m + 1 << ": ";
                for (int y = 0; y < NbYears; y++) {
                    cout << cplex.getValue(produce[m][y]) << "\t";
                }
                cout << endl;
            }
            cout << "\nSTATUS OTWARCIA" << endl;
            for (int m = 0; m < NbMines; m++) {
                cout << "Kopalnia " << m + 1 << ": ";
                for (int y = 0; y < NbYears; y++) {
                    int isOpen = (int)(cplex.getValue(open[m][y]) + 0.5);
                    cout << isOpen << "\t";
                }
                cout << endl;
            }

            cout << "\nSTATUS PRACY" << endl;
            for (int m = 0; m < NbMines; m++) {
                cout << "Kopalnia " << m + 1 << ": ";
                for (int y = 0; y < NbYears; y++) {
                    int isWorking = (int)(cplex.getValue(working[m][y]) + 0.5);
                    cout << isWorking << "\t";
                }
                cout << endl;
            }
        }
        else {
            cout << "Nie znaleziono rozwiazania." << endl;
        }

    }
    catch (IloException& e) {
        cerr << "Blad Concert: " << e << endl;
    }
    catch (...) {
        cerr << "Nieznany blad." << endl;
    }

    env.end();
    return 0;
}