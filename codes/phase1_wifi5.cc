#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/network-module.h"
#include "ns3/wifi-module.h"
#include "ns3/yans-wifi-helper.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace ns3;
using namespace std;

NS_LOG_COMPONENT_DEFINE("Phase1Wifi5");

struct SimulationConfig
{
    uint32_t nSta = 5;
    double radius = 5.0;
    double simulationTime = 10.0;
    double noiseFigure = 7.0;
    double txPowerDbm = 20.0;
    string flowCsv = "phase1_flows.csv";
    string summaryCsv = "phase1_summary.csv";
};

bool FileExists(const string& filename)
{
    ifstream f(filename.c_str());
    return f.good();
}

void ParseArguments(int argc, char* argv[], SimulationConfig& config)
{
    CommandLine cmd(__FILE__);
    cmd.AddValue("noiseFigure", "Receiver noise figure in dB", config.noiseFigure);
    cmd.AddValue("txPowerDbm", "Transmit power in dBm", config.txPowerDbm);
    cmd.AddValue("flowCsv", "CSV file for per-flow results", config.flowCsv);
    cmd.AddValue("summaryCsv", "CSV file for summary results", config.summaryCsv);
    cmd.Parse(argc, argv);
}

void CreateNodes(NodeContainer& apNode, NodeContainer& staNodes, NodeContainer& allNodes, uint32_t nSta)
{
    apNode.Create(1);
    staNodes.Create(nSta);
    allNodes.Add(apNode);
    allNodes.Add(staNodes);
}

void ConfigureMobility(NodeContainer& allNodes, uint32_t nSta, double radius)
{
    Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator>();
    positionAlloc->Add(Vector(0.0, 0.0, 0.0));

    const double pi = 3.14159265358979323846;

    for (uint32_t i = 0; i < nSta; ++i)
    {
        double angle = 2.0 * pi * i / nSta;
        double x = radius * cos(angle);
        double y = radius * sin(angle);
        positionAlloc->Add(Vector(x, y, 0.0));
    }

    MobilityHelper mobility;
    mobility.SetPositionAllocator(positionAlloc);
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(allNodes);
}

void ConfigureWifi(NodeContainer& apNode,
                   NodeContainer& staNodes,
                   NetDeviceContainer& apDevice,
                   NetDeviceContainer& staDevices,
                   double noiseFigure,
                   double txPowerDbm)
{
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211ac);

    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode",
                                 StringValue("VhtMcs7"),
                                 "ControlMode",
                                 StringValue("OfdmRate6Mbps"));

    YansWifiChannelHelper channel;
    channel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    channel.AddPropagationLoss("ns3::LogDistancePropagationLossModel",
                               "Exponent",
                               DoubleValue(3.0));

    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());
    phy.Set("ChannelSettings", StringValue("{0, 80, BAND_5GHZ, 0}"));
    phy.Set("RxNoiseFigure", DoubleValue(noiseFigure));
    phy.Set("TxPowerStart", DoubleValue(txPowerDbm));
    phy.Set("TxPowerEnd", DoubleValue(txPowerDbm));

    WifiMacHelper mac;
    Ssid ssid = Ssid("phase1-wifi5-network");

    mac.SetType("ns3::StaWifiMac",
                "Ssid",
                SsidValue(ssid),
                "ActiveProbing",
                BooleanValue(false));

    staDevices = wifi.Install(phy, mac, staNodes);

    mac.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid));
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
    address.SetBase("192.168.1.0", "255.255.255.0");

    Ipv4InterfaceContainer interfaces = address.Assign(allDevices);
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    return interfaces;
}

void InstallUdpEchoApplications(NodeContainer& apNode,
                                NodeContainer& staNodes,
                                Ipv4Address apAddress,
                                uint32_t nSta,
                                double simulationTime)
{
    uint16_t port = 9000;

    UdpEchoServerHelper echoServer(port);
    ApplicationContainer serverApps = echoServer.Install(apNode.Get(0));
    serverApps.Start(Seconds(0.0));
    serverApps.Stop(Seconds(simulationTime));

    for (uint32_t i = 0; i < nSta; ++i)
    {
        UdpEchoClientHelper echoClient(apAddress, port);

        uint32_t packetSize = ((i == 0) || (i == 2) || (i == 4)) ? 1024 : 512;

        echoClient.SetAttribute("MaxPackets", UintegerValue(100000));
        echoClient.SetAttribute("Interval", TimeValue(Seconds(0.5)));
        echoClient.SetAttribute("PacketSize", UintegerValue(packetSize));

        ApplicationContainer clientApp = echoClient.Install(staNodes.Get(i));
        clientApp.Start(Seconds(0.0));
        clientApp.Stop(Seconds(simulationTime));
    }
}

void PrintScenarioInfo(const SimulationConfig& config, Ipv4Address apAddress)
{
    cout << "\n================ PHASE 1: Wi-Fi 5 / 802.11ac ================\n";
    cout << "Simulation time: " << config.simulationTime << " s\n";
    cout << "Number of STAs: " << config.nSta << "\n";
    cout << "STA distance from AP: " << config.radius << " m\n";
    cout << "Noise figure: " << config.noiseFigure << " dB\n";
    cout << "Tx power: " << config.txPowerDbm << " dBm\n";
    cout << "AP IP address: " << apAddress << "\n";
    cout << "---------------------------------------------------------------\n";
}

void PrintAndSaveResults(const SimulationConfig& config,
                         FlowMonitorHelper& flowmon,
                         Ptr<FlowMonitor> monitor,
                         Ipv4Address apAddress)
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
        flowOut << "noiseFigureDb,txPowerDbm,flowId,sourceAddress,destinationAddress,"
                << "txPackets,rxPackets,lostPackets,throughputMbps,meanDelayMs\n";
    }

    if (!summaryFileAlreadyExists)
    {
        summaryOut << "noiseFigureDb,txPowerDbm,observedUplinkFlows,"
                   << "averageThroughputMbps,averageDelayMs,jainFairnessIndex\n";
    }

    vector<double> throughputs;
    double sumThroughput = 0.0;
    double sumDelay = 0.0;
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

        throughputs.push_back(throughputMbps);
        sumThroughput += throughputMbps;
        sumDelay += meanDelayMs;
        observedUplinkFlows++;

        cout << "Flow " << flowId << " | "
             << tuple.sourceAddress << " -> " << tuple.destinationAddress << "\n";
        cout << "  Tx packets: " << fs.txPackets << "\n";
        cout << "  Rx packets: " << fs.rxPackets << "\n";
        cout << "  Lost packets: " << lostPackets << "\n";
        cout << "  Throughput: " << fixed << setprecision(6)
             << throughputMbps << " Mbps\n";
        cout << "  Mean delay: " << fixed << setprecision(6)
             << meanDelayMs << " ms\n";
        cout << "---------------------------------------------------------------\n";

        flowOut << fixed << setprecision(9)
                << config.noiseFigure << ","
                << config.txPowerDbm << ","
                << flowId << ","
                << tuple.sourceAddress << ","
                << tuple.destinationAddress << ","
                << fs.txPackets << ","
                << fs.rxPackets << ","
                << lostPackets << ","
                << throughputMbps << ","
                << meanDelayMs << "\n";
    }

    while (throughputs.size() < config.nSta)
    {
        throughputs.push_back(0.0);
    }

    double avgThroughput = 0.0;
    double avgDelay = 0.0;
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

    if (sumSq > 0.0)
    {
        jain = (sumThroughput * sumThroughput) / (config.nSta * sumSq);
    }

    cout << "\n================ SUMMARY ================\n";
    cout << "Observed uplink flows: " << observedUplinkFlows << " / " << config.nSta << "\n";
    cout << "Average throughput: " << fixed << setprecision(6)
         << avgThroughput << " Mbps\n";
    cout << "Average delay: " << fixed << setprecision(6)
         << avgDelay << " ms\n";
    cout << "Jain's Fairness Index: " << fixed << setprecision(6)
         << jain << "\n";
    cout << "Flow CSV: " << config.flowCsv << "\n";
    cout << "Summary CSV: " << config.summaryCsv << "\n";
    cout << "=========================================\n\n";

    summaryOut << fixed << setprecision(9)
               << config.noiseFigure << ","
               << config.txPowerDbm << ","
               << observedUplinkFlows << ","
               << avgThroughput << ","
               << avgDelay << ","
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
    ConfigureMobility(allNodes, config.nSta, config.radius);

    NetDeviceContainer apDevice;
    NetDeviceContainer staDevices;

    ConfigureWifi(apNode,
                  staNodes,
                  apDevice,
                  staDevices,
                  config.noiseFigure,
                  config.txPowerDbm);

    Ipv4InterfaceContainer interfaces = ConfigureInternet(allNodes, apDevice, staDevices);
    Ipv4Address apAddress = interfaces.GetAddress(0);

    InstallUdpEchoApplications(apNode,
                               staNodes,
                               apAddress,
                               config.nSta,
                               config.simulationTime);

    FlowMonitorHelper flowmon;
    Ptr<FlowMonitor> monitor = flowmon.InstallAll();

    Simulator::Stop(Seconds(config.simulationTime));

    Simulator::Run();

    PrintScenarioInfo(config, apAddress);
    PrintAndSaveResults(config, flowmon, monitor, apAddress);

    Simulator::Destroy();

    return 0;
}