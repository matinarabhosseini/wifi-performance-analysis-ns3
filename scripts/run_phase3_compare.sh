#!/bin/bash
cd ~/Downloads/ns-allinone-3.41/ns-3.41

rm phase3_summary_c500.csv phase3_flows_c500.csv phase3_stations_c500.csv 2>/dev/null
rm phase3_summary_c1000.csv phase3_flows_c1000.csv phase3_stations_c1000.csv 2>/dev/null
rm phase3_summary_c2000.csv phase3_flows_c2000.csv phase3_stations_c2000.csv 2>/dev/null

./ns3 run "scratch/phase3_uora --nSta=40 --simulationTime=3 --noiseFigure=7 --mcs=7 --channelWidth=40 --guardIntervalNs=800 --antennas=2 --spatialStreams=2 --ulPsduSize=500 --maxCreditsUs=500 --minDistance=2 --maxDistance=20 --intervalMs=100 --packetSize=93 --enableUlOfdma=1 --enableBsrp=1 --useCentral26TonesRus=1 --flowCsv=phase3_flows_c500.csv --summaryCsv=phase3_summary_c500.csv --stationCsv=phase3_stations_c500.csv"

./ns3 run "scratch/phase3_uora --nSta=40 --simulationTime=3 --noiseFigure=7 --mcs=7 --channelWidth=40 --guardIntervalNs=800 --antennas=2 --spatialStreams=2 --ulPsduSize=500 --maxCreditsUs=1000 --minDistance=2 --maxDistance=20 --intervalMs=100 --packetSize=93 --enableUlOfdma=1 --enableBsrp=1 --useCentral26TonesRus=1 --flowCsv=phase3_flows_c1000.csv --summaryCsv=phase3_summary_c1000.csv --stationCsv=phase3_stations_c1000.csv"

./ns3 run "scratch/phase3_uora --nSta=40 --simulationTime=3 --noiseFigure=7 --mcs=7 --channelWidth=40 --guardIntervalNs=800 --antennas=2 --spatialStreams=2 --ulPsduSize=500 --maxCreditsUs=2000 --minDistance=2 --maxDistance=20 --intervalMs=100 --packetSize=93 --enableUlOfdma=1 --enableBsrp=1 --useCentral26TonesRus=1 --flowCsv=phase3_flows_c2000.csv --summaryCsv=phase3_summary_c2000.csv --stationCsv=phase3_stations_c2000.csv"

echo "========== MaxCredits 500 =========="
cat phase3_summary_c500.csv

echo ""
echo "========== MaxCredits 1000 =========="
cat phase3_summary_c1000.csv

echo ""
echo "========== MaxCredits 2000 =========="
cat phase3_summary_c2000.csv