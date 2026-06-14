#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/he-phy.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/network-module.h"
#include "ns3/spectrum-wifi-helper.h"
#include "ns3/wifi-acknowledgment.h"
#include "ns3/wifi-module.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace ns3;
using namespace std;

NS_LOG_COMPONENT_DEFINE("Phase3Uora");

struct SimulationConfig
{
    uint32_t nSta = 40;
    uint32_t mcs = 7;
    uint32_t channelWidth = 40;
    uint32_t guardIntervalNs = 800;
    uint32_t antennas = 2;
    uint32_t spatialStreams = 2;
    uint32_t ulPsduSize = 500;
    uint32_t packetSize = 93;
    uint32_t maxCreditsUs = 1000;
    double minDistance = 2.0;
    double maxDistance = 20.0;
    double simulationTime = 10.0;
    double noiseFigure = 7.0;
    double txPowerDbm = 20.0;
    double intervalMs = 5.0;
    bool enableUlOfdma = true;
    bool enableBsrp = true;
    bool useCentral26TonesRus = true;
    uint32_t seed = 1;
    string flowCsv = "phase3_flows.csv";
    string summaryCsv = "phase3_summary.csv";
    string stationCsv = "phase3_stations.csv";
};

bool FileExists(const string& filename)
{
    ifstream f(filename.c_str());
    return f.good();
}

void ParseArguments(int argc, char* argv[], SimulationConfig& config)
{
    CommandLine cmd(__FILE__);
    cmd.AddValue("nSta", "Number of stations", config.nSta);
    cmd.AddValue("mcs", "HE MCS index", config.mcs);
    cmd.AddValue("channelWidth", "Channel width in MHz", config.channelWidth);
    cmd.AddValue("guardIntervalNs", "HE guard interval in nanoseconds", config.guardIntervalNs);
    cmd.AddValue("antennas", "Number of antennas", config.antennas);
    cmd.AddValue("spatialStreams", "Number of spatial streams", config.spatialStreams);
    cmd.AddValue("ulPsduSize", "UL PSDU size used by the multi-user scheduler", config.ulPsduSize);
    cmd.AddValue("maxCreditsUs", "Maximum credits in microseconds", config.maxCreditsUs);
    cmd.AddValue("minDistance", "Minimum STA distance from AP", config.minDistance);
    cmd.AddValue("maxDistance", "Maximum STA distance from AP", config.maxDistance);
    cmd.AddValue("simulationTime", "Simulation time in seconds", config.simulationTime);
    cmd.AddValue("noiseFigure", "Receiver noise figure in dB", config.noiseFigure);
    cmd.AddValue("txPowerDbm", "Transmit power in dBm", config.txPowerDbm);
    cmd.AddValue("intervalMs", "UDP client interval in milliseconds", config.intervalMs);
    cmd.AddValue("packetSize", "UDP packet size in bytes", config.packetSize);
    cmd.AddValue("enableUlOfdma", "Enable UL OFDMA", config.enableUlOfdma);
    cmd.AddValue("enableBsrp", "Enable BSRP", config.enableBsrp);
    cmd.AddValue("useCentral26TonesRus", "Use central 26-tone RUs", config.useCentral26TonesRus);
    cmd.AddValue("seed", "Random seed", config.seed);
    cmd.AddValue("flowCsv", "CSV file for per-flow results", config.flowCsv);
    cmd.AddValue("summaryCsv", "CSV file for summary results", config.summaryCsv);
    cmd.AddValue("stationCsv", "CSV file for station positions", config.stationCsv);
    cmd.Parse(argc, argv);
}

void CreateNodes(NodeContainer& apNode, NodeContainer& staNodes, NodeContainer& allNodes, uint32_t nSta)
{
    apNode.Create(1);
    staNodes.Create(nSta);
    allNodes.Add(apNode);
    allNodes.Add(staNodes);
}

vector<double> ConfigureMobility(NodeContainer& allNodes,
                                 uint32_t nSta,
                                 double minDistance,
                                 double maxDistance,
                                 uint32_t seed)
{
    RngSeedManager::SetSeed(seed);
    RngSeedManager::SetRun(1);

    Ptr<UniformRandomVariable> distanceRv = CreateObject<UniformRandomVariable>();
    distanceRv->SetAttribute("Min", DoubleValue(minDistance));
    distanceRv->SetAttribute("Max", DoubleValue(maxDistance));

    Ptr<UniformRandomVariable> angleRv = CreateObject<UniformRandomVariable>();
    angleRv->SetAttribute("Min", DoubleValue(0.0));
    angleRv->SetAttribute("Max", DoubleValue(2.0 * 3.14159265358979323846));

    Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator>();
    vector<double> distances;

    positionAlloc->Add(Vector(0.0, 0.0, 3.0));

    for (uint32_t i = 0; i < nSta; ++i)
    {
        double distance = distanceRv->GetValue();
        double angle = angleRv->GetValue();
        double x = distance * cos(angle);
        double y = distance * sin(angle);

        distances.push_back(distance);
        positionAlloc->Add(Vector(x, y, 1.5));
    }

    MobilityHelper mobility;
    mobility.SetPositionAllocator(positionAlloc);
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(allNodes);

    return distances;
}

void ConfigureWifi(NodeContainer& apNode,
                   NodeContainer& staNodes,
                   NetDeviceContainer& apDevice,
                   NetDeviceContainer& staDevices,
                   const SimulationConfig& config)
{
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211ax);

    ostringstream dataMode;
    dataMode << "HeMcs" << config.mcs;

    uint64_t nonHtRefRateMbps = HePhy::GetNonHtReferenceRate(config.mcs) / 1000000;

    ostringstream controlMode;
    controlMode << "OfdmRate" << nonHtRefRateMbps << "Mbps";

    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode",
                                 StringValue(dataMode.str()),
                                 "ControlMode",
                                 StringValue(controlMode.str()));

    wifi.ConfigHeOptions("GuardInterval", TimeValue(NanoSeconds(config.guardIntervalNs)));

    Config::SetDefault("ns3::WifiDefaultAckManager::DlMuAckSequenceType",
                       EnumValue(WifiAcknowledgment::DL_MU_AGGREGATE_TF));

    Ptr<MultiModelSpectrumChannel> spectrumChannel = CreateObject<MultiModelSpectrumChannel>();
    Ptr<LogDistancePropagationLossModel> lossModel = CreateObject<LogDistancePropagationLossModel>();
    lossModel->SetAttribute("Exponent", DoubleValue(3.0));
    spectrumChannel->AddPropagationLossModel(lossModel);

    SpectrumWifiPhyHelper phy;
    phy.SetChannel(spectrumChannel);

    ostringstream channelSettings;
    channelSettings << "{0, " << config.channelWidth << ", BAND_5GHZ, 0}";

    phy.Set("ChannelSettings", StringValue(channelSettings.str()));
    phy.Set("RxNoiseFigure", DoubleValue(config.noiseFigure));
    phy.Set("TxPowerStart", DoubleValue(config.txPowerDbm));
    phy.Set("TxPowerEnd", DoubleValue(config.txPowerDbm));
    phy.Set("Antennas", UintegerValue(config.antennas));
    phy.Set("MaxSupportedTxSpatialStreams", UintegerValue(config.spatialStreams));
    phy.Set("MaxSupportedRxSpatialStreams", UintegerValue(config.spatialStreams));

    WifiMacHelper mac;
    Ssid ssid = Ssid("phase3-uora-network");

    mac.SetType("ns3::StaWifiMac",
                "Ssid",
                SsidValue(ssid),
                "ActiveProbing",
                BooleanValue(false));

    staDevices = wifi.Install(phy, mac, staNodes);

    mac.SetMultiUserScheduler("ns3::RrMultiUserScheduler",
                              "NStations",
                              UintegerValue(config.nSta),
                              "EnableUlOfdma",
                              BooleanValue(config.enableUlOfdma),
                              "EnableBsrp",
                              BooleanValue(config.enableBsrp),
                              "UseCentral26TonesRus",
                              BooleanValue(config.useCentral26TonesRus),
                              "UlPsduSize",
                              UintegerValue(config.ulPsduSize),
                              "MaxCredits",
                              TimeValue(MicroSeconds(config.maxCreditsUs)));

    mac.SetType("ns3::ApWifiMac",
                "EnableBeaconJitter",
                BooleanValue(false),
                "Ssid",
                SsidValue(ssid));

    apDevice = wifi.Install(phy, mac, apNode);
}

Ipv4InterfaceContainer ConfigureInternet(NodeContainer& allNodes,
                                         NetDeviceContainer& apDevice,
                                         NetDeviceContainer& staDevices)
{
    InternetStackHelper stack;
    stack.Install(allNodes);

    NetDeviceContainer allDevices;
    allDevices.Add(apDevice);
    allDevices.Add(staDevices);

    Ipv4AddressHelper address;
    address.SetBase("192.168.3.0", "255.255.255.0");

    Ipv4InterfaceContainer interfaces = address.Assign(allDevices);
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    return interfaces;
}

void InstallApplications(NodeContainer& apNode,
                         NodeContainer& staNodes,
                         Ipv4Address apAddress,
                         const SimulationConfig& config)
{
    uint16_t port = 9002;

    Address sinkAddress(InetSocketAddress(Ipv4Address::GetAny(), port));
    PacketSinkHelper packetSinkHelper("ns3::UdpSocketFactory", sinkAddress);
    ApplicationContainer sinkApp = packetSinkHelper.Install(apNode.Get(0));
    sinkApp.Start(Seconds(0.0));
    sinkApp.Stop(Seconds(config.simulationTime));

    Ptr<UniformRandomVariable> startRv = CreateObject<UniformRandomVariable>();
    startRv->SetAttribute("Min", DoubleValue(0.1));
    startRv->SetAttribute("Max", DoubleValue(1.0));

    for (uint32_t i = 0; i < config.nSta; ++i)
    {
        UdpClientHelper client(apAddress, port);
        client.SetAttribute("MaxPackets", UintegerValue(1000000));
        client.SetAttribute("Interval", TimeValue(MilliSeconds(config.intervalMs)));
        client.SetAttribute("PacketSize", UintegerValue(config.packetSize));

        ApplicationContainer clientApp = client.Install(staNodes.Get(i));
        double startTime = startRv->GetValue();
        clientApp.Start(Seconds(startTime));
        clientApp.Stop(Seconds(config.simulationTime));
    }
}

void SaveStationInfo(const SimulationConfig& config,
                     const vector<double>& distances,
                     Ipv4InterfaceContainer interfaces)
{
    ofstream out(config.stationCsv);

    out << "stationIndex,ipAddress,distanceFromApMeters\n";

    for (uint32_t i = 0; i < config.nSta; ++i)
    {
        Ipv4Address ip = interfaces.GetAddress(i + 1);
        out << i + 1 << ","
            << ip << ","
            << fixed << setprecision(6) << distances[i] << "\n";
    }

    out.close();
}

void PrintScenarioInfo(const SimulationConfig& config, Ipv4Address apAddress)
{
    cout << "\n================ PHASE 3: Wi-Fi 6 UORA / UL OFDMA ================\n";
    cout << "Simulation time: " << config.simulationTime << " s\n";
    cout << "Number of STAs: " << config.nSta << "\n";
    cout << "Distance range from AP: " << config.minDistance << " m to "
         << config.maxDistance << " m\n";
    cout << "Noise figure: " << config.noiseFigure << " dB\n";
    cout << "Tx power: " << config.txPowerDbm << " dBm\n";
    cout << "MCS: HeMcs" << config.mcs << "\n";
    cout << "Channel width: " << config.channelWidth << " MHz\n";
    cout << "Guard interval: " << config.guardIntervalNs << " ns\n";
    cout << "Antennas: " << config.antennas << "\n";
    cout << "Spatial streams: " << config.spatialStreams << "\n";
    cout << "UL OFDMA: " << (config.enableUlOfdma ? "enabled" : "disabled") << "\n";
    cout << "BSRP: " << (config.enableBsrp ? "enabled" : "disabled") << "\n";
    cout << "UseCentral26TonesRus: " << (config.useCentral26TonesRus ? "enabled" : "disabled") << "\n";
    cout << "UlPsduSize: " << config.ulPsduSize << " bytes\n";
    cout << "MaxCredits: " << config.maxCreditsUs << " us\n";
    cout << "UDP packet size: " << config.packetSize << " bytes\n";
    cout << "UDP interval: " << config.intervalMs << " ms\n";
    cout << "AP IP address: " << apAddress << "\n";
    cout << "-------------------------------------------------------------------\n";
}

void PrintAndSaveResults(const SimulationConfig& config,
                         FlowMonitorHelper& flowmon,
                         Ptr<FlowMonitor> monitor,
                         Ipv4Address apAddress,
                         Ipv4InterfaceContainer interfaces,
                         const vector<double>& distances)
{
    monitor->CheckForLostPackets();

    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowmon.GetClassifier());
    map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats();

    bool flowFileAlreadyExists = FileExists(config.flowCsv);
    bool summaryFileAlreadyExists = FileExists(config.summaryCsv);

    ofstream flowOut(config.flowCsv, ios::app);
    ofstream summaryOut(config.summaryCsv, ios::app);

    if (!flowFileAlreadyExists)
    {
        flowOut << "standard,nSta,mcs,channelWidthMHz,guardIntervalNs,antennas,spatialStreams,"
                << "ulOfdma,bsrp,useCentral26TonesRus,ulPsduSize,maxCreditsUs,"
                << "noiseFigureDb,txPowerDbm,flowId,sourceAddress,destinationAddress,"
                << "stationIndex,distanceFromApMeters,txPackets,rxPackets,lostPackets,"
                << "throughputMbps,meanDelayMs,lossRatio\n";
    }

    if (!summaryFileAlreadyExists)
    {
        summaryOut << "standard,nSta,mcs,channelWidthMHz,guardIntervalNs,antennas,spatialStreams,"
                   << "ulOfdma,bsrp,useCentral26TonesRus,ulPsduSize,maxCreditsUs,"
                   << "noiseFigureDb,txPowerDbm,observedUplinkFlows,"
                   << "averageThroughputMbps,averageDelayMs,packetLossRatio,jainFairnessIndex\n";
    }

    vector<double> throughputs;
    double sumThroughput = 0.0;
    double sumDelay = 0.0;
    uint64_t totalTxPackets = 0;
    uint64_t totalRxPackets = 0;
    uint64_t totalLostPackets = 0;
    uint32_t observedUplinkFlows = 0;

    for (const auto& item : stats)
    {
        FlowId flowId = item.first;
        FlowMonitor::FlowStats fs = item.second;
        Ipv4FlowClassifier::FiveTuple tuple = classifier->FindFlow(flowId);

        if (tuple.protocol != 17 || tuple.destinationAddress != apAddress)
        {
            continue;
        }

        double duration = 0.0;

        if (fs.rxPackets > 0)
        {
            duration = (fs.timeLastRxPacket - fs.timeFirstTxPacket).GetSeconds();
        }

        if (duration <= 0.0)
        {
            duration = config.simulationTime;
        }

        double throughputMbps = (fs.rxBytes * 8.0) / duration / 1000000.0;
        double meanDelayMs = 0.0;

        if (fs.rxPackets > 0)
        {
            meanDelayMs = fs.delaySum.GetSeconds() * 1000.0 / fs.rxPackets;
        }

        uint32_t lostPackets = 0;

        if (fs.txPackets >= fs.rxPackets)
        {
            lostPackets = fs.txPackets - fs.rxPackets;
        }

        double lossRatio = 0.0;

        if (fs.txPackets > 0)
        {
            lossRatio = static_cast<double>(lostPackets) / static_cast<double>(fs.txPackets);
        }

        uint32_t stationIndex = 0;
        double distance = 0.0;

        for (uint32_t i = 0; i < config.nSta; ++i)
        {
            if (tuple.sourceAddress == interfaces.GetAddress(i + 1))
            {
                stationIndex = i + 1;
                distance = distances[i];
                break;
            }
        }

        throughputs.push_back(throughputMbps);
        sumThroughput += throughputMbps;
        sumDelay += meanDelayMs;
        observedUplinkFlows++;

        totalTxPackets += fs.txPackets;
        totalRxPackets += fs.rxPackets;
        totalLostPackets += lostPackets;

        cout << "Flow " << flowId << " | STA " << stationIndex << " | "
             << tuple.sourceAddress << " -> " << tuple.destinationAddress << "\n";
        cout << "  Distance from AP: " << fixed << setprecision(3) << distance << " m\n";
        cout << "  Tx packets: " << fs.txPackets << "\n";
        cout << "  Rx packets: " << fs.rxPackets << "\n";
        cout << "  Lost packets: " << lostPackets << "\n";
        cout << "  Loss ratio: " << fixed << setprecision(6) << lossRatio << "\n";
        cout << "  Throughput: " << fixed << setprecision(6)
             << throughputMbps << " Mbps\n";
        cout << "  Mean delay: " << fixed << setprecision(6)
             << meanDelayMs << " ms\n";
        cout << "-------------------------------------------------------------------\n";

        flowOut << fixed << setprecision(9)
                << "WiFi6-UORA,"
                << config.nSta << ","
                << config.mcs << ","
                << config.channelWidth << ","
                << config.guardIntervalNs << ","
                << config.antennas << ","
                << config.spatialStreams << ","
                << config.enableUlOfdma << ","
                << config.enableBsrp << ","
                << config.useCentral26TonesRus << ","
                << config.ulPsduSize << ","
                << config.maxCreditsUs << ","
                << config.noiseFigure << ","
                << config.txPowerDbm << ","
                << flowId << ","
                << tuple.sourceAddress << ","
                << tuple.destinationAddress << ","
                << stationIndex << ","
                << distance << ","
                << fs.txPackets << ","
                << fs.rxPackets << ","
                << lostPackets << ","
                << throughputMbps << ","
                << meanDelayMs << ","
                << lossRatio << "\n";
    }

    while (throughputs.size() < config.nSta)
    {
        throughputs.push_back(0.0);
    }

    double avgThroughput = 0.0;
    double avgDelay = 0.0;
    double packetLossRatio = 0.0;
    double jain = 0.0;
    double sumSq = 0.0;

    for (double t : throughputs)
    {
        sumSq += t * t;
    }

    if (config.nSta > 0)
    {
        avgThroughput = sumThroughput / config.nSta;
    }

    if (observedUplinkFlows > 0)
    {
        avgDelay = sumDelay / observedUplinkFlows;
    }

    if (totalTxPackets > 0)
    {
        packetLossRatio = static_cast<double>(totalLostPackets) / static_cast<double>(totalTxPackets);
    }

    if (sumSq > 0.0)
    {
        jain = (sumThroughput * sumThroughput) / (config.nSta * sumSq);
    }

    cout << "\n================ SUMMARY ================\n";
    cout << "Observed uplink flows: " << observedUplinkFlows << " / " << config.nSta << "\n";
    cout << "Total tx packets: " << totalTxPackets << "\n";
    cout << "Total rx packets: " << totalRxPackets << "\n";
    cout << "Total lost packets: " << totalLostPackets << "\n";
    cout << "Packet loss ratio: " << fixed << setprecision(6) << packetLossRatio << "\n";
    cout << "Average throughput: " << fixed << setprecision(6)
         << avgThroughput << " Mbps\n";
    cout << "Average delay: " << fixed << setprecision(6)
         << avgDelay << " ms\n";
    cout << "Jain's Fairness Index: " << fixed << setprecision(6)
         << jain << "\n";
    cout << "Flow CSV: " << config.flowCsv << "\n";
    cout << "Summary CSV: " << config.summaryCsv << "\n";
    cout << "Station CSV: " << config.stationCsv << "\n";
    cout << "=========================================\n\n";

    summaryOut << fixed << setprecision(9)
               << "WiFi6-UORA,"
               << config.nSta << ","
               << config.mcs << ","
               << config.channelWidth << ","
               << config.guardIntervalNs << ","
               << config.antennas << ","
               << config.spatialStreams << ","
               << config.enableUlOfdma << ","
               << config.enableBsrp << ","
               << config.useCentral26TonesRus << ","
               << config.ulPsduSize << ","
               << config.maxCreditsUs << ","
               << config.noiseFigure << ","
               << config.txPowerDbm << ","
               << observedUplinkFlows << ","
               << avgThroughput << ","
               << avgDelay << ","
               << packetLossRatio << ","
               << jain << "\n";

    flowOut.close();
    summaryOut.close();
}

int main(int argc, char* argv[])
{
    SimulationConfig config;
    ParseArguments(argc, argv, config);

    NodeContainer apNode;
    NodeContainer staNodes;
    NodeContainer allNodes;

    CreateNodes(apNode, staNodes, allNodes, config.nSta);

    vector<double> distances = ConfigureMobility(allNodes,
                                                 config.nSta,
                                                 config.minDistance,
                                                 config.maxDistance,
                                                 config.seed);

    NetDeviceContainer apDevice;
    NetDeviceContainer staDevices;

    ConfigureWifi(apNode, staNodes, apDevice, staDevices, config);

    Ipv4InterfaceContainer interfaces = ConfigureInternet(allNodes, apDevice, staDevices);
    Ipv4Address apAddress = interfaces.GetAddress(0);

    SaveStationInfo(config, distances, interfaces);

    InstallApplications(apNode, staNodes, apAddress, config);

    FlowMonitorHelper flowmon;
    Ptr<FlowMonitor> monitor = flowmon.InstallAll();

    Simulator::Stop(Seconds(config.simulationTime));
    Simulator::Run();

    PrintScenarioInfo(config, apAddress);
    PrintAndSaveResults(config, flowmon, monitor, apAddress, interfaces, distances);

    Simulator::Destroy();

    return 0;
}