#include "FederateUnit.hh"

#ifdef TRACE
auto* out = &std::wcout;
#else
decltype(std::wcout)* out = nullptr;
#endif

#define debug()																										\
	if (out)																										\
	*out

using std::wcout;
using std::endl;

std::wostream& operator<<(std::wostream& os, const VariableLengthData& v)
{
	os << "{" << v.size() << "}";

	if (v.size() != 0) {
		auto prev = os.fill('0');
		os << "0" << std::hex;

		for (auto i(0u); i < v.size(); ++i) {
			if (i == 0) {
				os << "x";
			}
			else if (i % 4 == 0) {
				os << ":";
			}
			os << std::setw(2) << static_cast<const uint8_t*>(v.data())[i];
		}

		os << std::dec;
		os.fill(prev);
	}
	return os;
}

std::wostream& operator<<(std::wostream& os, const AttributeHandleValueMap& v)
{
	os << "m{ ";
	for (const auto& element : v) {
		os << element.first << " = " << element.second << ", ";
	}
	os << "} ";
	return os;
}

FederateUnit::FederateUnit(const std::wstring federation_name, int index, bool is_last_federate, int lookahead)
	: index(index), 
	my_federation_name(std::move(federation_name)), 
	_my_federate_name{L"federate" + std::to_wstring(index)},
	my_federate_name{_my_federate_name},
	is_last_federate(is_last_federate),
	total_time_waited(0),
	stepnumbers(0),
	my_time_interval(lookahead)
{
	std::string filename = "federate" + std::to_string(index) + 
#ifdef CERTI_USE_DISTANCE_MATRIX
		"MatrixON.log";
#else
		"MatrixOFF.log";
#endif
	logfile.open(filename.c_str(), std::ios::app);

	auto start = std::chrono::system_clock::now();
	std::time_t run_time = std::chrono::system_clock::to_time_t(start);
	logfile << "\n\nRun";

#ifdef CERTI_USE_DISTANCE_MATRIX
	logfile << " with distance matrix ON ";
#else
	logfile << " with distance matrix OFF ";
#endif
	logfile << "at time " << std::ctime(&run_time);

	//logfile << endl;
	// wcout << __func__ << endl;
	// wcout << my_federate_name << " Time interval is  " << my_time_interval.toString() << endl;
	// wcout << "Priming " << my_federate_name << endl;
	my_ambassador->connect(*this, HLA_EVOKED);

	createOrJoin();

	if (isCreator()) {
		register_sync_point(L"Init");
	}

	synchronize(L"Init");
	waitForSynchronization(L"Init");

	publishAndSubscribe();

	enableTimeRegulation();

	
	// wcout << my_federate_name << " before initial ticking" << endl;
	sleep(1);
	tick();
	// wcout << my_federate_name << " after initial ticking" << endl;
	init();
	declare();

	// wcout << "Declaring finished for " << my_federate_name << endl;

	if (isCreator()) {
		// wcout << my_federate_name << " registering the Start sync point" << endl;
		register_sync_point(L"Start");
	}
	synchronize(L"Start");
	waitForSynchronization(L"Start");
	// wcout << my_federate_name << " have gone through the sync point" << endl;

	// wcout << "Synchronization OK for " << my_federate_name << endl;
	
	int step_count{0};
    // auto time_point = std::chrono::system_clock::now();
	auto launch_time = std::chrono::system_clock::now();
    while (my_local_time < timeGoal) {
        step();

        //if (i % 50 == 0) {
            //auto now = std::chrono::system_clock::now();
            //wcout << my_federate_name << " steps per second: "
                  //<< 5.0e11 / std::chrono::duration_cast<std::chrono::nanoseconds>(now - time_point).count() << endl;
            //time_point = now;
        //}
    }

	auto now = std::chrono::system_clock::now();
	wcout << my_federate_name << " time reached after " <<
		std::chrono::duration_cast<std::chrono::milliseconds>(now - launch_time).count() << " milliseconds" << endl;
	logfile  << "Time reached after " <<
		std::chrono::duration_cast<std::chrono::milliseconds>(now - launch_time).count() << " milliseconds" << endl;

	disableTimeRegulation();
	if (isCreator()) {
		 //  wcout << my_federate_name << " registering the Start sync point" << endl;
		 register_sync_point(L"Wrapup");
	 }
	 synchronize(L"Wrapup");
	 waitForSynchronization(L"Wrapup");
	
	wcout << my_federate_name << " now resigning" << endl;

}

FederateUnit::~FederateUnit()
{
	logfile << "Median time of " << total_time_waited/(double)stepnumbers << " over " << stepnumbers << " steps" << endl;
	logfile.close();
	resignAndDelete();
}

bool FederateUnit::isCreator() const
{
	return has_created;
}

bool FederateUnit::hasSynchronizationPending(const std::wstring& label)
{
	auto find_it = std::find(begin(my_synchronization_points), end(my_synchronization_points), label);

	return find_it != end(my_synchronization_points);
}

void FederateUnit::enableCollisions()
{
	has_collision_enabled = true;
}

void FederateUnit::createOrJoin()
{
	//wcout << __func__ << endl;
	try {
		my_ambassador->createFederationExecution(my_federation_name, L"DistanceMatrix.xml");
		has_created = true;
		//wcout << "Created federation \"" << my_federation_name << "\"" << endl;;
	}
	catch (FederationExecutionAlreadyExists& e) {
	}

	//std::vector<std::wstring> modules;
	//if (has_created) {
		//modules.emplace_back(L"Create.xml");
	//}
	//else {
		//modules.emplace_back(L"Join.xml");
	//}

	my_handle = my_ambassador->joinFederationExecution(my_federate_name, L"FederateUnit", my_federation_name);// modules);
	//wcout << "Joined federation\n";
}

void FederateUnit::register_sync_point(const std::wstring& label)
{
	//wcout << __func__ << ", label:" << label << endl;

	std::wstring tag{L""};
	my_ambassador->registerFederationSynchronizationPoint(label, {tag.c_str(), tag.size()});

	show_sync_points();
}

void FederateUnit::synchronize(const std::wstring& label)
{
	//wcout << __func__ << ", label:" << label << endl;

	waitForAnnounce(label);

	my_ambassador->synchronizationPointAchieved(label, true);

	show_sync_points();
}

void FederateUnit::publishAndSubscribe()
{
	//wcout << __func__ << endl;

	// Not the first one : we subscribe to the previous one
	if (index != 0)
	{
	// wcout << my_federate_name << " subscribing to Object" << index - 1 << endl;
	auto subscription_handle = my_ambassador->getObjectClassHandle(L"Object" + std::to_wstring(index - 1));

	AttributeHandleSet attributes;
	attributes.insert(my_ambassador->getAttributeHandle(subscription_handle, L"Value"));
	my_ambassador->subscribeObjectClassAttributes(subscription_handle, attributes);

	// wcout << my_federate_name << " got handle " << subscription_handle << endl;
	}
	
	// Always publish all the time
	
	// wcout << my_federate_name << " publishing Object" << index << endl;
	auto publish_handle = my_ambassador->getObjectClassHandle(L"Object" + std::to_wstring(index));

	AttributeHandleSet attributes;
	attributes.insert(my_ambassador->getAttributeHandle(publish_handle, L"Value"));
	my_ambassador->publishObjectClassAttributes(publish_handle, attributes);
	// wcout << my_federate_name << " got handle " << publish_handle << endl;

}

void FederateUnit::enableTimeRegulation()
{
	//wcout << __func__ << endl;
	my_ambassador->enableTimeConstrained();

	while (!my_is_time_constrained) {
		tick();
	}

	my_ambassador->enableTimeRegulation(my_time_interval);

	while (!my_is_time_regulated) {
		tick();
	}
}

void FederateUnit::disableTimeRegulation()
{
	my_ambassador->disableTimeRegulation();
}

void FederateUnit::timeConstrainedEnabled(const rti1516e::LogicalTime& theFederateTime) throw(FederateInternalError)
{
	//wcout << __func__ << ", time=" << theFederateTime.toString() << endl;
	my_is_time_constrained = true;
}

void FederateUnit::timeRegulationEnabled(const rti1516e::LogicalTime& theFederateTime) throw(FederateInternalError)
{
	//wcout << __func__ << ", time=" << theFederateTime.toString() << endl;
	my_is_time_regulated = true;
}

void FederateUnit::tick()
{
#ifdef TRACE
	static unsigned int tick_count{0};
	++tick_count;
	//wcout << __func__ << tick_count << '\n';
#endif

	my_ambassador->evokeCallback(1.0);
}

void FederateUnit::init()
{
	//wcout << __func__ << endl;

	auto seed = std::stoi(my_handle.toString().substr(std::string("FederateHandle_").size()));

	//wcout << "seed: " << seed << endl;
}

void FederateUnit::declare()
{
	//wcout << __func__ << endl;
	auto publish_handle = my_ambassador->getObjectClassHandle(L"Object" + std::to_wstring(index));
	wcout << my_federate_name << " is accessing object handle : " << publish_handle << endl; 
	try {
	sent_object = my_ambassador->registerObjectInstance(
								publish_handle,
								my_federate_name + L"_Object" + std::to_wstring(index));
	wcout << "Registered object with handle " << sent_object << endl;
	}
	catch (rti1516e::ObjectClassNotPublished& e)
	{
		wcout << my_federate_name << " could not register Object" << index << endl;
		exit(1);
	}
}

void FederateUnit::stepNER()
{
#ifdef TRACE
	static unsigned int step_count{0};
	++step_count;
	//wcout << __func__ << step_count << '\n';
#endif

	my_time_granted = false;

	//wcout << "time at start is " << my_local_time.toString() << endl;

	my_ambassador->queryLogicalTime(my_local_time);

	//wcout << "after query, time is " << my_local_time.toString() << endl;

	auto target_time = RTI1516fedTime{my_local_time};
	target_time += my_time_interval;

	do
	{	
		my_time_granted = false;
	
		if (target_time > timeGoal)
			target_time = timeGoal;

		auto launch_time = std::chrono::high_resolution_clock::now();
		
		logfile << "Attempting to advance from " << my_local_time.getFedTime() << " to " << target_time.getFedTime() << endl;

		my_ambassador->nextMessageRequest(target_time);
		waitForTimeAdvanceGrant();

		auto now = std::chrono::high_resolution_clock::now();
		auto sum = std::chrono::duration_cast<std::chrono::nanoseconds>(now - launch_time).count();
		total_time_waited += sum;
		stepnumbers++;
		logfile <<  "Step reached after " << sum << " nanoseconds" << endl;
		
		
		// Get the current time
		my_ambassador->queryLogicalTime(my_local_time);
		logfile << "Reached logical time " << my_local_time.getFedTime() << endl;

		if (is_last_federate)
			usleep(10000);
		else 
			usleep(5000);

	}
	while (!(my_local_time == target_time));
	auto next_step = RTI1516fedTime{my_local_time};
	next_step += my_time_interval;
	updateObject(next_step);

}

void FederateUnit::step()
{
#ifdef TRACE
	static unsigned int step_count{0};
	++step_count;
	//wcout << __func__ << step_count << '\n';
#endif

	my_time_granted = false;

	//wcout << "time at start is " << my_local_time.toString() << endl;

	my_ambassador->queryLogicalTime(my_local_time);

	//wcout << "after query, time is " << my_local_time.toString() << endl;

	auto time_aux = RTI1516fedTime{my_local_time};
	time_aux += my_time_interval;
	
	if (time_aux > timeGoal)
		time_aux = timeGoal;
	

	// wcout << my_federate_name << "request advance to " << time_aux.toString() << endl;

	my_time_granted = false;
	auto launch_time = std::chrono::high_resolution_clock::now();
	my_ambassador->timeAdvanceRequest(time_aux);
	waitForTimeAdvanceGrant();
	auto now = std::chrono::high_resolution_clock::now();
	auto sum = std::chrono::duration_cast<std::chrono::nanoseconds>(now - launch_time).count();
	total_time_waited += sum;
	stepnumbers++;
	logfile <<  "Step reached after " << sum << " nanoseconds" << endl;

	//wcout << "after wait for grant, time is " << my_local_time.toString() << endl;

	auto next_step = RTI1516fedTime{my_local_time};
	next_step += my_time_interval;

	if(is_last_federate)
	{
		usleep(10000);
	}
	else
	{
		usleep(5000);
	}

	updateObject(next_step);

}

void FederateUnit::resignAndDelete()
{
	//wcout << __func__ << endl;
	my_ambassador->resignFederationExecution(CANCEL_THEN_DELETE_THEN_DIVEST);

	try {
		//wcout << my_federation_name << endl;
		my_ambassador->destroyFederationExecution(my_federation_name);
	}
	catch (FederatesCurrentlyJoined& e) {
		// We are not the last one, die and let the last one destroy the federation
	}
	catch(FederationExecutionDoesNotExist& e)
	{
		// The federation destruction might have been already called by another federate during
		// a race condition
	}
}

//void FederateUnit::sendCollision(const Ball& other, const LogicalTime& time)
//{
	//static const auto collision_handle = my_ambassador->getInteractionClassHandle(L"Collision");
	//static const auto param_ball_handle = my_ambassador->getParameterHandle(collision_handle, L"Ball");
	//static const auto param_dx_handle = my_ambassador->getParameterHandle(collision_handle, L"DX");
	//static const auto param_dy_handle = my_ambassador->getParameterHandle(collision_handle, L"DY");

	//libhla::MessageBuffer buffer;

	//ParameterHandleValueMap parameters;

	//parameters[param_ball_handle] = other.getHandle().encode();

	//buffer.reset();
	//buffer.write_double(my_ball.getDX());
	//buffer.updateReservedBytes();
	//parameters[param_dx_handle] = VariableLengthData(static_cast<char*>(buffer(0)), buffer.size());

	//buffer.reset();
	//buffer.write_double(my_ball.getDY());
	//buffer.updateReservedBytes();
	//parameters[param_dy_handle] = VariableLengthData(static_cast<char*>(buffer(0)), buffer.size());

	//std::wstring tag{L""};
	//my_ambassador->sendInteraction(collision_handle, parameters, {tag.c_str(), tag.size()}, time);
//}

void FederateUnit::updateObject(const LogicalTime& time)
{
	static const auto object_handle = my_ambassador->getObjectClassHandle(L"Object" + std::to_wstring(index));
	static const auto attribute_handle = my_ambassador->getAttributeHandle(object_handle, L"Value");

	libhla::MessageBuffer buffer;

	AttributeHandleValueMap attributes;

	buffer.reset();
	buffer.write_double(my_local_time.getFedTime() + my_time_interval.getInterval());
	buffer.updateReservedBytes();
	attributes[attribute_handle] = VariableLengthData(static_cast<char*>(buffer(0)), buffer.size());

	//wcout << "SEND::" << attributes << endl;

	std::wstring tag{L""};
	my_ambassador->updateAttributeValues(sent_object, attributes, {tag.c_str(), tag.size()}, time);
}

void FederateUnit::announceSynchronizationPoint(
	const std::wstring& label, const VariableLengthData& /*theUserSuppliedTag*/) throw(FederateInternalError)
{
	//wcout << __func__ << ", label:" << label << endl;
	my_synchronization_points.push_back(label);
}

void FederateUnit::waitForAnnounce(const std::wstring& label)
{
	//wcout << __func__ << ", label:" << label << endl;

	show_sync_points();

	while (!hasSynchronizationPending(label)) {
		tick();
	}

	show_sync_points();
}

void FederateUnit::federationSynchronized(const std::wstring& label,
									 const FederateHandleSet& /*failedToSyncSet*/) throw(FederateInternalError)
{
	//wcout << __func__ << ", label:" << label << endl;
	//wcout << L"Federation synchronized on label " << label << endl;
	auto find_it = std::find(begin(my_synchronization_points), end(my_synchronization_points), label);
	if (find_it == end(my_synchronization_points)) {
		throw FederateInternalError(L"Synchronization point <" + label + L"> achieved but never announced");
	}
	my_synchronization_points.erase(find_it);
}

void FederateUnit::waitForSynchronization(const std::wstring& label)
{
	//wcout << __func__ << ", label:" << label << endl;

	show_sync_points();

	while (hasSynchronizationPending(label)) {
		tick();
	}

	show_sync_points();
}

void FederateUnit::timeAdvanceGrant(const LogicalTime& theTime) throw(FederateInternalError)
{
	my_local_time = theTime;
	my_time_granted = true;
}

void FederateUnit::waitForTimeAdvanceGrant()
{
	while (!my_time_granted) {
		// wcout << my_federate_name << " waiting for time advance" << endl;
		tick();
	}
}

void FederateUnit::discoverObjectInstance(rti1516e::ObjectInstanceHandle theObject,
									 rti1516e::ObjectClassHandle theObjectClass,
									 const std::wstring& /*theObjectInstanceName*/) throw(FederateInternalError)
{
	wcout << __func__ << ", theObject=" << theObject << endl;

	if (!index)
	{
		if (theObjectClass == my_ambassador->getObjectClassHandle(L"Object" + std::to_wstring(index - 1))) {
			//wcout << "Add other ball, handle=" << theObject << endl;
			received_object = std::move(theObject);
		}
	}
}

void FederateUnit::discoverObjectInstance(rti1516e::ObjectInstanceHandle theObject,
									 rti1516e::ObjectClassHandle /*theObjectClass*/,
									 const std::wstring& /*theObjectInstanceName*/,
									 rti1516e::FederateHandle /*producingFederate*/) throw(FederateInternalError)
{
	//wcout << "########		  " << __func__ << " 2, theObject=" << theObject << endl;
	//getchar();
}

void FederateUnit::receiveInteraction(rti1516e::InteractionClassHandle theInteraction,
								 const ParameterHandleValueMap& theParameterValues,
								 const rti1516e::VariableLengthData& /*theUserSuppliedTag*/,
								 rti1516e::OrderType /*sentOrder*/,
								 rti1516e::TransportationType /*theType*/,
								 const rti1516e::LogicalTime& /*theTime*/,
								 rti1516e::OrderType /*receivedOrder*/,
								 rti1516e::MessageRetractionHandle /*theHandle*/,
								 rti1516e::SupplementalReceiveInfo /*theReceiveInfo*/) throw(FederateInternalError)
{
	//wcout << __func__ << ", theInteraction=" << theInteraction << endl;

	//static const auto collision_handle = my_ambassador->getInteractionClassHandle(L"Collision");
	//static const auto param_ball_handle = my_ambassador->getParameterHandle(collision_handle, L"Ball");
	//static const auto param_dx_handle = my_ambassador->getParameterHandle(collision_handle, L"DX");
	//static const auto param_dy_handle = my_ambassador->getParameterHandle(collision_handle, L"DY");

	//if (theInteraction == collision_handle) {
		////wcout << "Collision" << endl;

		//try {
			//auto handle = theParameterValues.at(param_ball_handle);
			//if (std::memcmp(handle.data(), my_ball.getHandle().encode().data(), handle.size()) == 0) {
				//libhla::MessageBuffer mb;

				//auto param_dx = theParameterValues.at(param_dx_handle);

				//mb.resize(param_dx.size());
				//mb.reset();
				//std::memcpy(static_cast<char*>(mb(0)), param_dx.data(), param_dx.size());
				//mb.assumeSizeFromReservedBytes();

				//my_ball.setDX(mb.read_double());

				//auto param_dy = theParameterValues.at(param_dx_handle);

				//mb.resize(param_dy.size());
				//mb.reset();
				//std::memcpy(static_cast<char*>(mb(0)), param_dy.data(), param_dy.size());
				//mb.assumeSizeFromReservedBytes();

				//my_ball.setDY(mb.read_double());

				////wcout << "[" << my_local_time.toString() << "] New ball position: x=" << my_ball.getX()
						//<< ", y=" << my_ball.getY() << std::endl;
			//}
		//}
		//catch (std::out_of_range& e) {
			////wcout << "The interaction should have all three parameters, skip.\n";
		//}
	//}
}

void FederateUnit::receiveInteraction(rti1516e::InteractionClassHandle theInteraction,
								 const ParameterHandleValueMap& /*theParameterValues*/,
								 const rti1516e::VariableLengthData& /*theUserSuppliedTag*/,
								 rti1516e::OrderType /*sentOrder*/,
								 rti1516e::TransportationType /*theType*/,
								 const rti1516e::LogicalTime& /*theTime*/,
								 rti1516e::OrderType /*receivedOrder*/,
								 rti1516e::SupplementalReceiveInfo /*theReceiveInfo*/) throw(FederateInternalError)
{
	//wcout << "########		  " << __func__ << " 2, theInteraction=" << theInteraction << endl;
	//getchar();
}

void FederateUnit::receiveInteraction(rti1516e::InteractionClassHandle theInteraction,
								 const ParameterHandleValueMap& /*theParameterValues*/,
								 const rti1516e::VariableLengthData& /*theUserSuppliedTag*/,
								 rti1516e::OrderType /*sentOrder*/,
								 rti1516e::TransportationType /*theType*/,
								 rti1516e::SupplementalReceiveInfo /*theReceiveInfo*/) throw(FederateInternalError)
{
	//wcout << "########		  " << __func__ << " 3, theInteraction=" << theInteraction << endl;
	//getchar();
}

void FederateUnit::reflectAttributeValues(rti1516e::ObjectInstanceHandle theObject,
									 const AttributeHandleValueMap& theAttributeValues,
									 const rti1516e::VariableLengthData& /*theUserSuppliedTag*/,
									 rti1516e::OrderType /*sentOrder*/,
									 rti1516e::TransportationType /*theType*/,
									 const rti1516e::LogicalTime& /*theTime*/,
									 rti1516e::OrderType /*receivedOrder*/,
									 rti1516e::MessageRetractionHandle /*theHandle*/,
									 rti1516e::SupplementalReflectInfo /*theReflectInfo*/) throw(FederateInternalError)
{
	//wcout << my_federate_name << " receiving an attribute value" << endl;
	//wcout << __func__ << ", theObject=" << theObject << endl;

	//wcout << "RECEIVE::" << theAttributeValues << endl;

	// federate0 doesn't receive objects
	if (index)
	{
		static const auto object_handle = my_ambassador->getObjectClassHandle(L"Object" + std::to_wstring(index - 1));
		static const auto attribute_handle = my_ambassador->getAttributeHandle(object_handle, L"Value");


		for (const auto& kv : theAttributeValues)
		{
			if (kv.first == attribute_handle)
			{
				libhla::MessageBuffer mb;
				mb.resize(kv.second.size());
				mb.reset();
				std::memcpy(static_cast<char*>(mb(0)), kv.second.data(), kv.second.size());
				mb.assumeSizeFromReservedBytes();

				double received_message = mb.read_double();

				// Checking for time discrepancy
				if (received_message < my_local_time.getFedTime())
				{
					 wcout << "Received a message emitted for time " << received_message << 
							" but received at time " << my_local_time.getFedTime() << endl;
					 throw FederateInternalError(L"Time discrepancy within the federate.");
				}
			}
		}
	}


	//auto find_it = std::find_if(
		//begin(other_objects), end(other_objects), [&](const Ball& other) { return other.getHandle() == theObject; });

	//if (find_it != end(other_objects)) {
		//auto& otherBall = *find_it;

		//otherBall.erase();

		//for (const auto& kv : theAttributeValues) {
			//decltype(&Ball::updateX) fun = nullptr;

			//if (kv.first == attribute_pos_x_handle) {
				//fun = &Ball::updateX;
			//}
			//else if (kv.first == attribute_pos_y_handle) {
				//fun = &Ball::updateY;
			//}

			//if (fun) {
				//libhla::MessageBuffer mb;
				//mb.resize(kv.second.size());
				//mb.reset();
				//std::memcpy(static_cast<char*>(mb(0)), kv.second.data(), kv.second.size());
				//mb.assumeSizeFromReservedBytes();
				//(otherBall.*fun)(mb.read_double());
				//otherBall.setActive();
			//}
		//}

		//otherBall.display();

		//wcout << "[" << my_local_time.toString() << "] Other ball position: handle=" << otherBall.getHandle()
				//<< ", x=" << otherBall.getX() << ", y=" << otherBall.getY() << std::endl;
	//}
}

void FederateUnit::reflectAttributeValues(rti1516e::ObjectInstanceHandle theObject,
									 const AttributeHandleValueMap& /*theAttributeValues*/,
									 const rti1516e::VariableLengthData& /*theUserSuppliedTag*/,
									 rti1516e::OrderType /*sentOrder*/,
									 rti1516e::TransportationType /*theType*/,
									 const rti1516e::LogicalTime& /*theTime*/,
									 rti1516e::OrderType /*receivedOrder*/,
									 rti1516e::SupplementalReflectInfo /*theReflectInfo*/) throw(FederateInternalError)
{
	//wcout << "########		  " << __func__ << " 2, theObject=" << theObject << endl;
	getchar();
}

void FederateUnit::reflectAttributeValues(rti1516e::ObjectInstanceHandle theObject,
									 const AttributeHandleValueMap& /*theAttributeValues*/,
									 const rti1516e::VariableLengthData& /*theUserSuppliedTag*/,
									 rti1516e::OrderType /*sentOrder*/,
									 rti1516e::TransportationType /*theType*/,
									 rti1516e::SupplementalReflectInfo /*theReflectInfo*/) throw(FederateInternalError)
{
	//wcout << "########		  " << __func__ << " 3, theObject=" << theObject << endl;
	getchar();
}

void FederateUnit::show_sync_points() const
{
#ifdef TRACE
	//wcout << "	Current synchronization points: {\n";
	for (const auto& point : my_synchronization_points) {
		//wcout << "	  - " << point << '\n';
	}
	//wcout << "	}" << endl;
#endif

}
