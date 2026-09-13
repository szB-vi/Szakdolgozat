library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

package hopfield is                                        
    type tomb is array (0 to 21) of INTEGER range -1 to 1;
    type tomb_2d is array (0 to 21, 0 to 21) of integer range -8 to 7;
    type mintaTomb is array (0 to 2) of INTEGER range -1000 to 100;
end package;


library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
use work.hopfield.all;


entity hpNeuron is                              --ledek hasznalata majd hogy lehessen latni valamit a kódbol kivulrol
    generic(
        sulySor : INTEGER := 22;
        sulyOszlop : INTEGER := 22;
        mintaSzam : INTEGER := 3;
        bias : INTEGER := 1              --enumaretad hasznalata?
    );
    port(
        start : in std_logic;
        clk : in std_logic;
        rst : in std_logic;
        nAllapotki : out tomb;
        nAllapotbe : in tomb;
        uj_Allapotki : out tomb;
        uj_Allapotbe : in tomb;
        sulyokki : out tomb_2d;
        sulyokbe : in tomb_2d;
        tanitoAllapot : in tomb_2d;
        done : out std_logic
        
    );

end hpNeuron;

architecture beh of hpNeuron is                                                 --FSM egy fgvlepteto
    signal nAllapot : tomb;
    signal sulyok_reg : tomb_2d := (others => (others => 0));
    type fsm is (kezdes, nullazas, sulyNullazas, sulySzamitasProcess, energiaProcess,   --processeket sorolja egymas utan, szekvencialis mukodes erdekeben
     frissitesProcess, felismeresProcess, vegzett);
    signal fgvlepteto : fsm := kezdes;       
    signal eTotal : mintaTomb := (others => 0);                  
    signal uj_Allapot : tomb;
    signal m_cnt : INTEGER range 0 to 2;
    signal i_cnt : integer range 0 to 21;
    signal j_cnt : integer range 0 to 21;
    signal max : INTEGER range 0 to 20;

    begin

        hopfield_szamitasok : process(clk, rst)                         --az összes c++ funkciokat itt
            variable eSulyok :  integer range -1000 to 100 := 0;            -- az összes visszaírása if-re
            variable eBias : integer range -1 to 1 := 0;
            variable ismeretlenMemoria : BOOLEAN := FALSE;
            variable seged : INTEGER range -1000 to 1000 := 0;
            variable talalatIndex : INTEGER range 0 to 4 := 4;
            variable talalat : BOOLEAN := true;

            begin
                if rst = '1' then
                    fgvlepteto <= kezdes;
                    m_cnt <= 0;
                    i_cnt <= 0;
                    j_cnt <= 0;
                    done <= '1';
                
                elsif rising_edge(clk) then                         --valami gombra inditani a programot kesobb
                    case fgvlepteto is
                        when kezdes =>
                            done <= '0';
                            fgvlepteto <= nullazas;
                        when nullazas =>
                            if i_cnt < 22 then 
                                if j_cnt < 22 then
                                    sulyok_reg(i_cnt,j_cnt) <=0;
                                    j_cnt <= j_cnt + 1;
                                end if;
                                i_cnt <= i_cnt + 1;
                            else
                                i_cnt <= 0;
                                j_cnt <= 0;
                                m_cnt <=0;
                                fgvlepteto <= sulySzamitasProcess;
                            end if;
                        when sulySzamitasProcess =>
                            if m_cnt < 3 then 
                                if i_cnt < 22 then
                                    if j_cnt < 22 then 
                                        if i_cnt/=j_cnt then
                                            sulyok_reg(i_cnt, j_cnt) <= sulyok_reg(i_cnt ,j_cnt) + (tanitoAllapot(m_cnt, i_cnt)*tanitoAllapot(m_cnt, j_cnt));
                                            else
                                                sulyok_reg(i_cnt,j_cnt) <= 0;
                                        end if;  
                                        j_cnt <= j_cnt+1;      
                                    else
                                        j_cnt <= 0;
                                        i_cnt <= i_cnt +1;
                                    end if;
                                else
                                    i_cnt <= 0;
                                    m_cnt <= m_cnt + 1;
                                end if;
                            else
                                m_cnt <= 0;   
                                i_cnt <= 0;
                                j_cnt <= 0; 
                                fgvlepteto <= energiaProcess; 
                        end if;
                
                        when energiaProcess =>                                  
                            if m_cnt < 3 then 
                                
                                if i_cnt < 22 then
                                        if j_cnt < 22 then 
                                            eSulyok := eSulyok + sulyok_reg(i_cnt, j_cnt)*tanitoAllapot(m_cnt, i_cnt)*tanitoAllapot(m_cnt, j_cnt);
                                            j_cnt <= j_cnt + 1;
                                        else
                                            eBias := eBias + (bias * tanitoAllapot(m_cnt, i_cnt));
                                            j_cnt <= 0;
                                            i_cnt <= i_cnt + 1;
                                        end if;
                                    
                                    else
                                        eTotal(m_cnt) <= -1*(eSulyok/2) - eBias;
                                        eSulyok := 0;
                                        eBias := 0;
                                        i_cnt <= 0;
                                        m_cnt <= m_cnt + 1;
                                end if;
                               -- eTotal(m_cnt) <= -1*(eSulyok/2) - eBias;
                            
                            else
                                m_cnt <= 0;
                                i_cnt <= 0;
                                j_cnt <= 0;
                                fgvlepteto <= frissitesProcess;
                            end if;

                        when frissitesProcess =>                        --atnezes!
                           
                            if max < 20 then
                                if i_cnt <22 then 
                                        if j_cnt < 22 then     
                                            seged := seged+ sulyok_reg(i_cnt, j_cnt) * nAllapot(j_cnt);
                                            j_cnt <= j_cnt + 1;
                                        else
                                            seged := seged - bias;

                                            if seged > 0 then
                                                if nAllapot(i_cnt) = -1 then 
                                                    ismeretlenMemoria := TRUE;
                                                    nAllapot(i_cnt) <= 1;
                                                elsif nAllapot(i_cnt) = 1 then 
                                                    nAllapot(i_cnt) <= 1;
                                                end if;

                                            elsif seged < 0 then 
                                                if nAllapot(i_cnt) < 0 then 
                                                    nAllapot(i_cnt) <= -1;
                                                elsif nAllapot(i_cnt) > 0 then 
                                                    nAllapot(i_cnt) <= -1;
                                                    ismeretlenMemoria := TRUE;
                                                end if;
                                            end if;

                                            if seged = 0 then
                                                if nAllapot(i_cnt) = -1 then 
                                                    ismeretlenMemoria := TRUE;
                                                    nAllapot(i_cnt) <= 1;
                                                elsif nAllapot(i_cnt) = 1 then 
                                                    nAllapot(i_cnt) <= 1;
                                                end if;
                                            end if;
                                            j_cnt <= 0;
                                            i_cnt <= i_cnt + 1;
                                            seged := 0;
                                        end if;

                                        else
                                            i_cnt <= 0;
                                            max <= max + 1;
                                            if not ismeretlenMemoria then
                                                max <= 0;
                                                i_cnt <= 0;
                                                j_cnt <= 0;
                                                fgvlepteto <= felismeresProcess;
                                            else
                                                ismeretlenMemoria := FALSE;
                                            end if;
                                    end if;     
                                else
                                    max <= 0;
                                    m_cnt <= 0;
                                    i_cnt <= 0;
                                    j_cnt <= 0;
                                    fgvlepteto <= felismeresProcess;     
                            end if;
                             
                        
                        
                        when felismeresProcess =>               --milyen visszajelzes vagy mit csinaljon?
                            if m_cnt < 3 then 
                                if i_cnt < 22 then
                                    if tanitoAllapot(m_cnt, i_cnt) /= nAllapot(i_cnt) then
                                        talalat := false;
                                    end if;
                                    i_cnt <= i_cnt +1;
                                else
                                        if talalat = true then
                                            talalatIndex := m_cnt;
                                        end if;
                                        talalat := true;
                                        i_cnt <= 0;
                                        m_cnt <= m_cnt +1 ;
                                    end if; 
                            else
                                fgvlepteto <= vegzett;
                                i_cnt <= 0;
                                m_cnt <= 0;
                            end if;

                        when vegzett =>
                            --kiiratas meg hatra van

                    end case;
            end if;
        end process hopfield_szamitasok;
    end beh;
