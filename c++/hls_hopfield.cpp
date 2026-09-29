//#include <iostream>
#define AP_INT_MAX_W 4096
#include <ap_int.h>
#include <ap_float.h>
#include <ap_fixed.h>
#include <hls_stream.h>
//#include <hls_math.h>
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


////////////////////////////////// int => ap_int<bit szam>
////////////////////////////////// float => ap_fixed<bit szam>
////////////////////////////////// cout-ok törlése, iostream

class hpNeuron 
{
private:

public:
    
    //static int
    ap_int<3> sulyok[sulySor][sulyOszlop];
    ap_int<3> tanitoAllapot[mintaSzam][sulySor];
    ap_int<3> nAllapot[sulySor];
    ap_int<2> uj_Allapot[sulySor];
    bool ismeretlenMemoria = false;
    ap_fixed<14, 10> eTotal[mintaSzam] = {0,0,0};   //-512,511 egész részt ír le
   
    

    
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
                    #pragma HLS PIPELINE II=1
                    if(i != j){
                       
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

        for(int m=0; m < mintaSzam; m++){
            eSulyok = 0;
            eBias = 0;
            eTotal[m] = 0;
            for(int i=0; i < sulySor;i++)
                {            
                    for(int j=0; j < sulyOszlop;j++)
                    {
                        #pragma HLS unroll factor = 2
                        eSulyok += sulyok[i][j]*tanitoAllapot[m][i]*tanitoAllapot[m][j];            
                    }
                #pragma HLS pipeline II=1
                eBias +=  bias*tanitoAllapot[m][i];
                }
            eTotal[m] = -0.5*eSulyok - eBias;
        }                     
    }
    
    void frissites(){
        int seged = 0;
        int max = 0;
            /////////////////////do while elhagyasa hls-ben
        
            for(int m=0; m < 20; m++){   
                #pragma hls TRIP_COUNT min = 3 max = 20 avg = 5
                ismeretlenMemoria = false;
       
            
                for(int i=0;i < sulySor;i++){
                    #pragma hls PIPELINE II=1
                    seged = 0;
                    for(int j=0;j < sulyOszlop;j++){
                        #pragma HLS UNROLL factor = 2
                        seged += sulyok[i][j] * nAllapot[j];
                    }
                    
                    seged -= bias; 
                    uj_Allapot[i] = (seged >= 0) ? 1 : -1;
                }

                for(int i=0;i < sulySor;i++){
                    #pragma hls PIPELINE II=1
                    if(nAllapot[i] != uj_Allapot[i]){
                            ismeretlenMemoria = true;
                    }
                    nAllapot[i] = uj_Allapot[i];
                }
                if (!ismeretlenMemoria) {
                    break;
                }
                
            }
            
           
        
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
       /* if(talalatIndex == -1){
            cout<<"nincs felismeres"<<endl;
        }else{
            cout<<"felismert mintaIndex: "<<talalatIndex+1<<endl;
        }*/


        }
  

};

void hpNeuron_top_function(ap_int<3> probaMinta[sulySor], ap_int<3> probaMintaKi[sulySor]){
    
    static hpNeuron szakdoga;
    #pragma hls ARRAY_PARTITION variable = szakdoga.sulyok block factor = 2 dim = 2
    #pragma hls ARRAY_PARTITION variable = szakdoga.tanitoAllapot block factor = 2 dim = 2
    #pragma hls ARRAY_PARTITION variable = szakdoga.nAllapot block factor = 2 dim = 2
    #pragma hls ARRAY_PARTITION variable = szakdoga.uj_Allapot block factor = 2 dim = 2
    #pragma hls ARRAY_PARTITION variable = szakdoga.eTotal
    
    szakdoga.sulySzamitas();
    szakdoga.energia();
    
    for (int i = 0; i < sulySor; i++) {
        #pragma hls pipeline II=1
        szakdoga.nAllapot[i] = probaMinta[i];
    }
    
    szakdoga.energia();
    szakdoga.energia();
    szakdoga.felismeres();

    for (int i = 0; i < sulySor;i++) {
        #pragma hls pipeline II = 1
        probaMintaKi[i] = szakdoga.nAllapot[i];
    }


    
}




/*
int hpNeuron :: tanitoAllapot[mintaSzam][sulySor] = {{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
                                                  {-1, -1, 1, -1, 1, -1, -1, -1, 1, -1, 1, -1, -1,-1, 1, 1, 1, 1, 1, 1, 1, 1},
                                                  {1, 1, -1, -1, -1, -1, -1, -1, -1, 1, 1, 1, 1, -1, -1, -1, -1, -1, -1, 1, 1, 1}};
*/
//tesztelésre létrehozni egy 2d-s tombot amibol lehessen válogatni mintákat


int main(){

   /* hpNeuron szakdoga;
    szakdoga.sulySzamitas();
    szakdoga.energia();
    
    int probaMinta[sulySor] = {-1, -1, 1, -1, 1, -1, -1, -1, 1, -1, 1, -1, -1,-1, 1, 1, 1, 1, 1, 1, 1, 1};

    for(int i=0;i < sulySor;i++){
        //#pragma  HLS pipeline II=1 rewind = false
        szakdoga.nAllapot[i] = probaMinta[i];
        }
    
    //cout<<"frissites elotti energiak: "<<endl;
    szakdoga.energia();
    for(int i=0;i<mintaSzam;i++){
        cout<<i+1<<". energia: "<<szakdoga.eTotal[i]<<endl;
    }
    //torzitas:
    
    szakdoga.nAllapot[0] = 1;       
    szakdoga.nAllapot[1] = 1;
    szakdoga.nAllapot[2] = 1;
    szakdoga.nAllapot[3] = 1;
    szakdoga.frissites();
    szakdoga.felismeres();
*/
    return 0;
}