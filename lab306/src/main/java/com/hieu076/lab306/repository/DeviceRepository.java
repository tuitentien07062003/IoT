package com.hieu076.lab306.repository;

import com.hieu076.lab306.model.Device;
import org.springframework.data.jpa.repository.JpaRepository;

public interface DeviceRepository extends JpaRepository<Device, Long> {
    Device findByTopic(String topic);
}
