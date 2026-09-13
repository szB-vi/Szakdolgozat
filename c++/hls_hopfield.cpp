#include <iostream>
/*#include <ap_int.h>
#include <ap_fixed.h>
#include <hls_stream.h>
#include <hls_math.h>
*/
#include <math.h>
#include <iterator>
/*
ap hasznalata:
typedef ap_fixed<16, 10> energy
typedef ap_int<2> allapot_t;
static allapot_t nAllapot[sulySor];
static energy eTotal[mintaSzam];

*/

                                         //ledek hasznalata majd hogy lehessen latni valamit a kódbol kivulrol
using namespace std;

#define sulySor 22
#define sulyOszlop 22       
#define bias 1                          //Aktivacios ertek, amit el kell erni hogy tuzeljen a neuron
#define mintaSzam 3                     //22db neuronra van szukség



class hpNeuron 
{
private:

public:
    
    static int sulyok[sulySor][sulyOszlop];
    static int tanitoAllapot[mintaSzam][sulySor];
    static int nAllapot[sulySor];
    static int uj_Allapot[sulySor];
    bool ismeretlenMemoria = false;
    float eTotal[mintaSzam] = {0,0,0};

    
    void sulySzamitas()    //ap_int bit szelesseg miatt
    {  
        for(int i=0;i < sulySor;i++){
            for(int j=0;j < sulyOszlop;j++){
                sulyok[i][j] = 0;
            }
        }
        for(int m=0;m < mintaSzam;m++){                                         
            for(int i=0; i < sulySor; i++){
                for (int j=0 ;j < sulyOszlop;j++)
                {
                    if(i != j){
                        //#pragma HLS PIPELINE II=1
                        sulyok[i][j] += tanitoAllapot[m][i] * tanitoAllapot[m][j];
                    }
                    else{
                        sulyok[i][j] = 0;
                    }
                } 
            }
        }
     
    }

    void energia()   //pragma unroll, pragma pipeline
    {   
        float eSulyok = 0;
        //float eTotal[mintaSzam] = {0,0,0};
        float eBias = 0;                                //Aktivacios energia osszeg

        for(int m=0;m<mintaSzam;m++){
            eSulyok = 0;
            eBias = 0;
            eTotal[m] = 0;
            for(int i=0; i < sulySor;i++)
                {            
                    for(int j=0; j < sulyOszlop;j++)
                    {
                        //#pragma HLS pipeline II=1
                        eSulyok += sulyok[i][j]*tanitoAllapot[m][i]*tanitoAllapot[m][j];            
                    }
                eBias +=  bias*tanitoAllapot[m][i];
                }
            eTotal[m] = -0.5*eSulyok - eBias;
        }                     
    }
    
    void frissites(){
        int seged = 0;
        int max = 0;
            
        do
        {
                ismeretlenMemoria = false;
       
            
                for(int i=0;i < sulySor;i++){
                    seged = 0;
                    for(int j=0;j < sulyOszlop;j++){
                        seged += sulyok[i][j] * nAllapot[j];
                    }
                    
                    seged -= bias; 
                    uj_Allapot[i] = (seged >= 0) ? 1 : -1;
                }

                for(int i=0;i < sulySor;i++){
                    if(nAllapot[i] != uj_Allapot[i]){
                            ismeretlenMemoria = true;
                    }
                    nAllapot[i] = uj_Allapot[i];
                }

                max ++;                

            } while (ismeretlenMemoria != false && max <=20);
           
        
    }



    void felismeres(){

        int talalatIndex = -1;
        for(int m=0;m < mintaSzam;m++){
            bool talalat = true;
            for(int i=0;i < sulySor;i++){
                if(tanitoAllapot[m][i] != nAllapot[i]){         //hibas mintaval kell osszenezni --> kell egy 1d-s tomb a hibas mintanak, a hibas mintat at kell kuldeni legalabb egyszer frissitesen sulyszamitason nem
                    talalat = false;  
                    break;
                }
            }

            if(talalat){
                talalatIndex = m;
                break;
            }
        }
        if(talalatIndex == -1){
            cout<<"nincs felismeres"<<endl;
        }else{
            cout<<"felismert mintaIndex: "<<talalatIndex+1<<endl;
        }


        }
  

};


int hpNeuron :: nAllapot[sulySor];
int hpNeuron :: uj_Allapot[sulySor];
int hpNeuron :: sulyok[sulySor][sulyOszlop];

 //megtanulasra mintak:

int hpNeuron :: tanitoAllapot[mintaSzam][sulySor] = {{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
                                                  {-1, -1, 1, -1, 1, -1, -1, -1, 1, -1, 1, -1, -1,-1, 1, 1, 1, 1, 1, 1, 1, 1},
                                                  {1, 1, -1, -1, -1, -1, -1, -1, -1, 1, 1, 1, 1, -1, -1, -1, -1, -1, -1, 1, 1, 1}};


//tesztelésre létrehozni egy 2d-s tombot amibol lehessen válogatni mintákat


int main(){

    hpNeuron szakdoga;
    szakdoga.sulySzamitas();
    szakdoga.energia();
    
    int probaMinta[sulySor] = {-1, -1, 1, -1, 1, -1, -1, -1, 1, -1, 1, -1, -1,-1, 1, 1, 1, 1, 1, 1, 1, 1};

    for(int i=0;i < sulySor;i++){
        //#pragma  HLS pipeline II=1 rewind = false
        szakdoga.nAllapot[i] = probaMinta[i];
        }
    
    cout<<"frissites elotti energiak: "<<endl;
    szakdoga.energia();
    for(int i=0;i<mintaSzam;i++){
        cout<<i+1<<". energia: "<<szakdoga.eTotal[i]<<endl;
    }
    //torzitas:
    
    /*szakdoga.nAllapot[0] = 1;       
    szakdoga.nAllapot[1] = 1;
    szakdoga.nAllapot[2] = 1;
    szakdoga.nAllapot[3] = 1;*/
    szakdoga.frissites();
    szakdoga.felismeres();

    return 0;
}
